#include "network.hpp"
#include "log.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0 // macOS: SIGPIPE is turned off per socket with SO_NOSIGPIPE instead
#endif

namespace {
    // Waits until `socket` is readable (or writable). Returns >0 if ready, 0 on timeout, <0 on error.
    int waitForSocket(int socket, int timeoutMs, bool forWrite = false) {
        fd_set set;
        FD_ZERO(&set);
        FD_SET(socket, &set);
        struct timeval timeout;
        timeout.tv_sec = timeoutMs / 1000;
        timeout.tv_usec = (timeoutMs % 1000) * 1000;
        return select(socket + 1, forWrite ? nullptr : &set, forWrite ? &set : nullptr, nullptr, &timeout);
    }

    void closeSocket(int& socket) {
        if (socket != -1) {
            close(socket);
            socket = -1;
        }
    }
}

NetworkManager::NetworkManager()
    : serverSocket(-1), peerSocket(-1), role(NetworkRole::NONE), isConnected(false), shouldStop(false) {}

NetworkManager::~NetworkManager() { cleanup(); }

void NetworkManager::configureSocket(int socket) {
#ifdef SO_NOSIGPIPE
    int on = 1;
    setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
#endif
    // small, frequent messages: don't wait to batch them
    int noDelay = 1;
    setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &noDelay, sizeof(noDelay));
}

// The address other machines on the network can reach us at. Connecting a UDP
// socket sends nothing; it only makes the OS pick the outgoing interface.
std::string NetworkManager::getLocalIP() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == -1) return "127.0.0.1"; // default

    struct sockaddr_in serv;
    memset(&serv, 0, sizeof(serv));
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = inet_addr("8.8.8.8"); // Google public DNS
    serv.sin_port = htons(53);

    if (connect(sock, (const struct sockaddr*)&serv, sizeof(serv)) == -1) {
        close(sock);
        return "127.0.0.1";
    }

    struct sockaddr_in name;
    socklen_t namelen = sizeof(name);
    int err = getsockname(sock, (struct sockaddr*)&name, &namelen);
    close(sock);
    if (err == -1) return "127.0.0.1";

    char buffer[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &name.sin_addr, buffer, INET_ADDRSTRLEN);
    return std::string(buffer);
}

bool NetworkManager::runHost(int port) {
    cleanup();

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        log_error("Error creating server socket");
        return false;
    }

    // Allow socket reuse
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == -1) {
        log_error("Error binding server socket: " + std::string(strerror(errno)));
        closeSocket(serverSocket);
        return false;
    }

    if (listen(serverSocket, 1) == -1) {
        log_error("Error listening on server socket: " + std::string(strerror(errno)));
        closeSocket(serverSocket);
        return false;
    }

    role = NetworkRole::HOST;
    log_info("Server started on " + getLocalIP() + ":" + std::to_string(port));

    startListening();
    return true;
}

bool NetworkManager::runClient(const std::string& host_ip, int port) {
    cleanup();

    if (!protocol::isValidIPv4(host_ip)) {
        log_error("Invalid IP format: " + host_ip);
        return false;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        log_error("Error creating client socket");
        return false;
    }

    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    if (inet_pton(AF_INET, host_ip.c_str(), &serverAddr.sin_addr) <= 0) {
        log_error("Invalid IP address: " + host_ip);
        closeSocket(sock);
        return false;
    }

    log_info("Attempting to connect to " + host_ip + ":" + std::to_string(port));

    // Connect without blocking, so a wrong IP times out after 3 seconds instead of hanging
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);

    int result = connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    if (result < 0 && errno != EINPROGRESS) {
        log_error("Immediate connect error: " + std::string(strerror(errno)));
        closeSocket(sock);
        return false;
    }

    if (result < 0 && waitForSocket(sock, 3000, true) <= 0) {
        log_error("Connection timeout or select() error");
        closeSocket(sock);
        return false;
    }

    int so_error = 0;
    socklen_t len = sizeof(so_error);
    getsockopt(sock, SOL_SOCKET, SO_ERROR, &so_error, &len);
    if (so_error != 0) {
        log_error("Connect failed: " + std::string(strerror(so_error)));
        closeSocket(sock);
        return false;
    }

    // Set socket back to blocking mode
    fcntl(sock, F_SETFL, flags);
    configureSocket(sock);

    peerSocket = sock;
    role = NetworkRole::CLIENT;
    isConnected = true;
    log_info("Successfully connected to server");

    startListening();
    return true;
}

void NetworkManager::startListening() {
    shouldStop = false;
    listenerThread = std::thread(&NetworkManager::listenForMessages, this);
}

bool NetworkManager::acceptClient() {
    while (!shouldStop) {
        int ready = waitForSocket(serverSocket, POLL_TIMEOUT_MS);
        if (ready == 0) continue; // nobody yet, check shouldStop again
        if (ready < 0) {
            if (errno == EINTR) continue;
            log_error("Error waiting for client: " + std::string(strerror(errno)));
            return false;
        }

        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);
        int sock = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (sock == -1) continue;
        if (shouldStop) { // cleanup() started while we were accepting
            close(sock);
            return false;
        }

        configureSocket(sock);
        char clientIP[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, INET_ADDRSTRLEN);
        log_info("Client connected from " + std::string(clientIP));

        peerSocket = sock;
        isConnected = true;
        return true;
    }
    return false;
}

void NetworkManager::listenForMessages() {
    if (role == NetworkRole::HOST && !acceptClient()) return;

    int sock = peerSocket;
    std::string pending; // bytes received that don't make a whole line yet
    char buffer[BUFFER_SIZE];

    while (!shouldStop) {
        int ready = waitForSocket(sock, POLL_TIMEOUT_MS);
        if (ready == 0) continue;
        if (ready < 0) {
            if (errno == EINTR) continue;
            log_error("Error waiting for data: " + std::string(strerror(errno)));
            isConnected = false;
            break;
        }

        ssize_t bytesReceived = recv(sock, buffer, sizeof(buffer), 0);
        if (bytesReceived > 0) {
            pending.append(buffer, static_cast<size_t>(bytesReceived));
            std::vector<std::string> lines = protocol::extractLines(pending);
            if (!lines.empty()) {
                std::lock_guard<std::mutex> lock(queueMutex);
                for (const auto& line : lines) messageQueue.push(protocol::parse(line));
            }
        } else if (bytesReceived == 0) {
            log_warning("Connection closed by peer");
            isConnected = false;
            break;
        } else if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK) {
            if (!shouldStop) log_error("Error receiving data: " + std::string(strerror(errno)));
            isConnected = false;
            break;
        }
    }
}

bool NetworkManager::sendMessage(const NetworkMessage& msg) {
    if (!isConnected) return false;

    std::string serialized = protocol::serialize(msg);
    std::lock_guard<std::mutex> lock(sendMutex);
    int sock = peerSocket;
    if (sock == -1) return false;

    // send() may write only part of the message; keep going until all of it is out
    size_t sent = 0;
    while (sent < serialized.size()) {
        ssize_t n = send(sock, serialized.data() + sent, serialized.size() - sent, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            log_error("Error sending data: " + std::string(strerror(errno)));
            isConnected = false;
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

bool NetworkManager::hasMessages() {
    std::lock_guard<std::mutex> lock(queueMutex);
    return !messageQueue.empty();
}

NetworkMessage NetworkManager::getNextMessage() {
    std::lock_guard<std::mutex> lock(queueMutex);
    if (messageQueue.empty()) return {"", "", ""};

    NetworkMessage msg = messageQueue.front();
    messageQueue.pop();
    return msg;
}

void NetworkManager::cleanup() {
    // Stop the listener first: it wakes up at least every POLL_TIMEOUT_MS to check shouldStop,
    // so the join is bounded, and the sockets are only closed once nothing else uses them.
    shouldStop = true;
    isConnected = false;

    int sock = peerSocket.exchange(-1);
    if (sock != -1) shutdown(sock, SHUT_RDWR); // also wakes a blocked recv()

    if (listenerThread.joinable()) listenerThread.join();

    closeSocket(sock);
    closeSocket(serverSocket);

    std::lock_guard<std::mutex> lock(queueMutex);
    while (!messageQueue.empty()) messageQueue.pop();

    role = NetworkRole::NONE;
}
