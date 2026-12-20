// protocol.hpp
//
// Wire format of the messages the two players exchange, kept apart from the
// socket code so it can be unit tested.
//
// TCP is a byte stream: one send() can arrive split over several recv() calls,
// and several sends can arrive in one. So every message is one line:
//
//     TYPE|SENDER|DATA\n
//
// with '\' and newlines inside the fields escaped, and the receiver buffers
// bytes until it has a whole line.

#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

struct NetworkMessage {
    std::string type;
    std::string data;
    std::string sender;
};

namespace protocol {

    // A receive buffer that grows past this without a newline is dropped.
    constexpr size_t MAX_LINE_LENGTH = 64 * 1024;

    std::string escape(const std::string& text);
    std::string unescape(const std::string& text);

    // The bytes to send for one message, newline included.
    std::string serialize(const NetworkMessage& msg);

    // Parses one line (without its newline). A line without the two '|'
    // separators becomes a message of type "RAW".
    NetworkMessage parse(const std::string& line);

    // Removes every complete line from the front of `buffer` and returns them;
    // an incomplete last line stays in the buffer for the next recv().
    std::vector<std::string> extractLines(std::string& buffer);

    // Number parsing that returns nullopt instead of throwing on bad input.
    std::optional<float> parseFloat(const std::string& text);
    // "x<separator>y", e.g. "12.5,40"
    std::optional<std::pair<float, float>> parseFloatPair(const std::string& text, char separator = ',');

    bool isValidIPv4(const std::string& ip);
}
