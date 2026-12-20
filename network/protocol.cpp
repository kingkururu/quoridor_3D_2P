// protocol.cpp

#include "protocol.hpp"

#include <cmath>
#include <cstdlib>
#include <regex>
#include <sstream>

namespace protocol {

    std::string escape(const std::string& text) {
        std::string out;
        out.reserve(text.size());
        for (char c : text) {
            if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else out += c;
        }
        return out;
    }

    std::string unescape(const std::string& text) {
        std::string out;
        out.reserve(text.size());
        for (size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '\\' && i + 1 < text.size()) {
                char next = text[++i];
                out += (next == 'n') ? '\n' : next;
            } else {
                out += text[i];
            }
        }
        return out;
    }

    std::string serialize(const NetworkMessage& msg) {
        return escape(msg.type) + "|" + escape(msg.sender) + "|" + escape(msg.data) + "\n";
    }

    NetworkMessage parse(const std::string& line) {
        NetworkMessage msg;

        // Simple parsing format: TYPE|SENDER|DATA
        size_t firstDelim = line.find('|');
        size_t secondDelim = (firstDelim == std::string::npos) ? std::string::npos : line.find('|', firstDelim + 1);

        if (secondDelim != std::string::npos) {
            msg.type = unescape(line.substr(0, firstDelim));
            msg.sender = unescape(line.substr(firstDelim + 1, secondDelim - firstDelim - 1));
            msg.data = unescape(line.substr(secondDelim + 1));
        } else {
            msg.type = "RAW";
            msg.sender = "UNKNOWN";
            msg.data = line;
        }
        return msg;
    }

    std::vector<std::string> extractLines(std::string& buffer) {
        std::vector<std::string> lines;
        size_t start = 0;
        size_t newline;
        while ((newline = buffer.find('\n', start)) != std::string::npos) {
            lines.push_back(buffer.substr(start, newline - start));
            start = newline + 1;
        }
        buffer.erase(0, start);
        if (buffer.size() > MAX_LINE_LENGTH) buffer.clear(); // garbage or a broken peer
        return lines;
    }

    std::optional<float> parseFloat(const std::string& text) {
        if (text.empty()) return std::nullopt;
        const char* begin = text.c_str();
        char* end = nullptr;
        float value = std::strtof(begin, &end);
        if (end == begin || *end != '\0' || !std::isfinite(value)) return std::nullopt;
        return value;
    }

    std::optional<std::pair<float, float>> parseFloatPair(const std::string& text, char separator) {
        size_t split = text.find(separator);
        if (split == std::string::npos) return std::nullopt;
        auto first = parseFloat(text.substr(0, split));
        auto second = parseFloat(text.substr(split + 1));
        if (!first || !second) return std::nullopt;
        return std::make_pair(*first, *second);
    }

    bool isValidIPv4(const std::string& ip) {
        static const std::regex ipv4Pattern(R"(^(\d{1,3}\.){3}\d{1,3}$)");
        if (!std::regex_match(ip, ipv4Pattern)) return false;

        std::istringstream iss(ip);
        std::string segment;
        while (std::getline(iss, segment, '.')) {
            if (std::stoi(segment) > 255) return false; // safe: the regex allows 1-3 digits only
        }
        return true;
    }
}
