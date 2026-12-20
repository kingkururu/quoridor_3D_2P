// network.hpp
//
// Two-player TCP connection over BSD sockets: one side hosts (listens on a
// port), the other joins with the host's IP. A background thread receives
// messages into a queue that the game loop drains each frame.

#pragma once

#include <atomic>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

#include "protocol.hpp"

enum class NetworkRole {
    NONE,
    HOST,
    CLIENT
};

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;

    // Core networking functions
    std::string getLocalIP();
    bool runHost(int port);
    bool runClient(const std::string& host_ip, int port);
    void cleanup();

    // Message handling
    bool sendMessage(const NetworkMessage& msg); // false if the message could not be sent
    bool hasMessages();
    NetworkMessage getNextMessage();

    // Status functions
    bool isNetworkConnected() const { return isConnected; }
    NetworkRole getRole() const { return role; }

private:
    static constexpr size_t BUFFER_SIZE = 1024;
    static constexpr int POLL_TIMEOUT_MS = 500; // how often the listener thread checks shouldStop

    int serverSocket;               // listening socket (host only)
    std::atomic<int> peerSocket;    // connection to the other player (both roles)
    std::atomic<NetworkRole> role;
    std::atomic<bool> isConnected;
    std::atomic<bool> shouldStop;

    // Threading for async communication
    std::thread listenerThread;
    std::queue<NetworkMessage> messageQueue;
    std::mutex queueMutex;
    std::mutex sendMutex;

    void startListening();
    void listenForMessages();
    bool acceptClient(); // host: waits for the other player to connect
    static void configureSocket(int socket);
};
