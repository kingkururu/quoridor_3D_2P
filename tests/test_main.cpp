// Unit tests for the parts of the game that don't need a window:
// the board rules, the network wire format, and a loopback connection.
//
//   make test

#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "network.hpp"
#include "protocol.hpp"
#include "rules.hpp"

namespace {
    int failures = 0;
    int checks = 0;

    void check(bool condition, const char* expression, const char* file, int line) {
        ++checks;
        if (!condition) {
            ++failures;
            std::printf("  FAILED %s:%d: %s\n", file, line, expression);
        }
    }

    struct TestCase { const char* name; std::function<void()> body; };
    std::vector<TestCase>& registry() { static std::vector<TestCase> tests; return tests; }
    struct Register { Register(const char* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); } };
}

#define CHECK(expr) check((expr), #expr, __FILE__, __LINE__)
#define TEST(name) static void name(); static Register register_##name(#name, name); static void name()

using rules::toIndex;
using rules::TileKind;

// an empty board: everything but the border is walkable
static std::vector<bool> emptyBoard() {
    std::vector<bool> walkable(rules::BOARD_TILES);
    for (int row = 0; row < rules::BOARD_ROWS; ++row) {
        for (int col = 0; col < rules::BOARD_COLS; ++col) {
            TileKind kind = rules::tileKindAt(row, col);
            walkable[toIndex(row, col)] = kind != TileKind::BorderLong && kind != TileKind::BorderShort && kind != TileKind::BorderTopBottom;
        }
    }
    return walkable;
}

static void placeWall(std::vector<bool>& walkable, int row, int col) {
    rules::WallPlacement wall = rules::wallTilesFor(toIndex(row, col));
    CHECK(wall.valid);
    for (size_t tile : wall.tiles) walkable[tile] = false;
}

static const size_t BLUE_START = toIndex(9, rules::P1_START_COL);
static const size_t RED_START = toIndex(9, rules::P2_START_COL);

// ---------------------------------------------------------------- rules

TEST(board_layout_has_expected_tiles) {
    CHECK(rules::tileKindAt(0, 5) == TileKind::BorderTopBottom);
    CHECK(rules::tileKindAt(18, 5) == TileKind::BorderTopBottom);
    CHECK(rules::tileKindAt(1, 0) == TileKind::BorderLong);
    CHECK(rules::tileKindAt(2, 20) == TileKind::BorderShort);
    CHECK(rules::tileKindAt(1, 1) == TileKind::P1Goal);
    CHECK(rules::tileKindAt(2, 1) == TileKind::P1Blank);
    CHECK(rules::tileKindAt(1, 19) == TileKind::P2Goal);
    CHECK(rules::tileKindAt(1, 2) == TileKind::Path);
    CHECK(rules::tileKindAt(1, 3) == TileKind::VerticalWallSlot);
    CHECK(rules::tileKindAt(2, 2) == TileKind::HorizontalWallSlot);
    CHECK(rules::tileKindAt(2, 3) == TileKind::Junction);

    // 9 x 9 path squares
    int pathSquares = 0;
    for (int row = 0; row < rules::BOARD_ROWS; ++row)
        for (int col = 0; col < rules::BOARD_COLS; ++col)
            if (rules::tileKindAt(row, col) == TileKind::Path) ++pathSquares;
    CHECK(pathSquares == 81);
}

TEST(every_row_has_the_same_pixel_width) {
    int expected = -1;
    for (int row = 0; row < rules::BOARD_ROWS; ++row) {
        int width = 0;
        for (int col = 0; col < rules::BOARD_COLS; ++col) width += rules::tileSize(rules::tileKindAt(row, col)).width;
        if (expected < 0) expected = width;
        CHECK(width == expected);
    }
}

TEST(start_tiles_and_adjacency) {
    CHECK(rules::isP1StartTile(BLUE_START));
    CHECK(!rules::isP1StartTile(toIndex(0, 1)));  // border
    CHECK(rules::isP2StartTile(RED_START));
    CHECK(rules::adjacentIndex(toIndex(9, 10), rules::Direction::Up, 2) == static_cast<int>(toIndex(7, 10)));
    CHECK(rules::adjacentIndex(toIndex(9, 10), rules::Direction::Left, 2) == static_cast<int>(toIndex(9, 8)));
    CHECK(rules::adjacentIndex(toIndex(1, 1), rules::Direction::Up, 2) == -1);
    CHECK(rules::opposite(rules::Direction::Left) == rules::Direction::Right);
}

TEST(wall_tiles_cover_slot_junction_slot) {
    rules::WallPlacement vertical = rules::wallTilesFor(toIndex(1, 3));
    CHECK(vertical.valid);
    CHECK(vertical.tiles[0] == toIndex(1, 3) && vertical.tiles[1] == toIndex(2, 3) && vertical.tiles[2] == toIndex(3, 3));

    rules::WallPlacement horizontal = rules::wallTilesFor(toIndex(2, 2));
    CHECK(horizontal.valid);
    CHECK(horizontal.tiles[0] == toIndex(2, 2) && horizontal.tiles[1] == toIndex(2, 3) && horizontal.tiles[2] == toIndex(2, 4));

    CHECK(!rules::wallTilesFor(toIndex(17, 3)).valid); // would run into the bottom border
    CHECK(!rules::wallTilesFor(toIndex(2, 18)).valid); // would run into the start column
    CHECK(!rules::wallTilesFor(toIndex(1, 2)).valid);  // a path square is not a wall slot
}

TEST(empty_board_has_paths_for_both_players) {
    std::vector<bool> board = emptyBoard();
    CHECK(rules::hasPathToColumn(board, BLUE_START, rules::P2_START_COL));
    CHECK(rules::hasPathToColumn(board, RED_START, rules::P1_START_COL));
}

TEST(walls_cannot_overlap_or_cross) {
    std::vector<bool> board = emptyBoard();
    placeWall(board, 9, 9); // vertical: (9,9) (10,9) (11,9)

    CHECK(!rules::canPlaceWall(board, toIndex(9, 9), BLUE_START, RED_START));   // same spot
    CHECK(!rules::canPlaceWall(board, toIndex(7, 9), BLUE_START, RED_START));   // overlaps (9,9)
    CHECK(!rules::canPlaceWall(board, toIndex(10, 8), BLUE_START, RED_START));  // crosses at junction (10,9)
    CHECK(rules::canPlaceWall(board, toIndex(5, 9), BLUE_START, RED_START));    // touches end to end: fine
}

TEST(wall_that_traps_a_player_is_rejected) {
    // a box around the squares (9,10) and (11,10), missing its bottom side
    std::vector<bool> board = emptyBoard();
    placeWall(board, 9, 9);   // left
    placeWall(board, 9, 11);  // right
    placeWall(board, 8, 10);  // top
    size_t bottom = toIndex(12, 10);

    size_t insideBox = toIndex(9, 10);
    CHECK(rules::hasPathToColumn(board, insideBox, rules::P2_START_COL));
    CHECK(!rules::canPlaceWall(board, bottom, insideBox, RED_START)); // would trap blue
    CHECK(!rules::canPlaceWall(board, bottom, BLUE_START, insideBox)); // would trap red
    CHECK(rules::canPlaceWall(board, bottom, BLUE_START, RED_START));  // nobody inside: allowed
}

TEST(pawn_between_squares_uses_its_square) {
    // a pawn's tile can be a gap while it moves; the path check treats it as the square before it
    std::vector<bool> board = emptyBoard();
    CHECK(rules::hasPathToColumn(board, toIndex(10, 10), rules::P2_START_COL));
    CHECK(rules::hasPathToColumn(board, toIndex(9, 11), rules::P1_START_COL));
}

// ---------------------------------------------------------------- protocol

TEST(message_roundtrip_with_separators_and_newlines) {
    NetworkMessage msg{"TEXT_STATE_SYNC", "a|b\nc\\d", "HOST"};
    std::string wire = protocol::serialize(msg);
    CHECK(wire.back() == '\n');
    CHECK(wire.find('\n') == wire.size() - 1); // exactly one newline: the frame end

    std::string buffer = wire;
    std::vector<std::string> lines = protocol::extractLines(buffer);
    CHECK(lines.size() == 1);
    NetworkMessage back = protocol::parse(lines[0]);
    CHECK(back.type == msg.type);
    CHECK(back.sender == msg.sender);
    CHECK(back.data == msg.data);
}

TEST(stream_split_and_merged_messages_are_reassembled) {
    std::string stream = protocol::serialize({"INPUT_STATE", "W:1", "HOST"}) +
                         protocol::serialize({"MOUSE_CLICK", "10,20", "HOST"}) +
                         protocol::serialize({"INPUT_STATE", "W:0", "HOST"});

    // feed the bytes in awkward chunks, like TCP may deliver them
    std::string buffer;
    std::vector<NetworkMessage> received;
    for (size_t pos = 0; pos < stream.size(); pos += 7) {
        buffer += stream.substr(pos, 7);
        for (const auto& line : protocol::extractLines(buffer)) received.push_back(protocol::parse(line));
    }

    CHECK(buffer.empty());
    CHECK(received.size() == 3);
    if (received.size() == 3) {
        CHECK(received[0].data == "W:1");
        CHECK(received[1].type == "MOUSE_CLICK" && received[1].data == "10,20");
        CHECK(received[2].data == "W:0");
    }
}

TEST(line_without_separators_is_raw) {
    NetworkMessage msg = protocol::parse("hello");
    CHECK(msg.type == "RAW");
    CHECK(msg.data == "hello");
}

TEST(number_parsing_rejects_garbage) {
    CHECK(protocol::parseFloat("12.5").value_or(0) == 12.5f);
    CHECK(!protocol::parseFloat(""));
    CHECK(!protocol::parseFloat("abc"));
    CHECK(!protocol::parseFloat("1.5x"));
    CHECK(!protocol::parseFloat("nan"));

    auto pair = protocol::parseFloatPair("3,-4.25");
    CHECK(pair && pair->first == 3.0f && pair->second == -4.25f);
    CHECK(!protocol::parseFloatPair("3"));
    CHECK(!protocol::parseFloatPair("3,"));
    CHECK(!protocol::parseFloatPair(",4"));
}

TEST(ipv4_validation) {
    CHECK(protocol::isValidIPv4("192.168.1.10"));
    CHECK(protocol::isValidIPv4("127.0.0.1"));
    CHECK(!protocol::isValidIPv4("256.1.1.1"));
    CHECK(!protocol::isValidIPv4("1.2.3"));
    CHECK(!protocol::isValidIPv4("1.2.3.4.5"));
    CHECK(!protocol::isValidIPv4("a.b.c.d"));
    CHECK(!protocol::isValidIPv4(""));
}

// ---------------------------------------------------------------- loopback network

template <typename Condition>
static bool waitFor(Condition condition, int timeoutMs = 3000) {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        if (condition()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return condition();
}

TEST(loopback_burst_arrives_complete_and_in_order) {
    const int port = 18473;
    NetworkManager host;
    NetworkManager client;

    CHECK(host.runHost(port));
    CHECK(client.runClient("127.0.0.1", port));
    CHECK(waitFor([&] { return host.isNetworkConnected(); }));

    // a burst of small messages: these get merged into the same TCP segments
    const int count = 500;
    for (int i = 0; i < count; ++i) {
        CHECK(client.sendMessage({"SEQ", std::to_string(i), "CLIENT"}));
    }
    CHECK(host.sendMessage({"TEXT_STATE_SYNC", "multi\nline|text", "HOST"}));

    std::vector<NetworkMessage> atHost;
    waitFor([&] {
        while (host.hasMessages()) atHost.push_back(host.getNextMessage());
        return atHost.size() >= static_cast<size_t>(count);
    });
    CHECK(atHost.size() == static_cast<size_t>(count));
    bool inOrder = true;
    for (size_t i = 0; i < atHost.size(); ++i) {
        if (atHost[i].type != "SEQ" || atHost[i].data != std::to_string(i)) inOrder = false;
    }
    CHECK(inOrder);

    CHECK(waitFor([&] { return client.hasMessages(); }));
    NetworkMessage atClient = client.getNextMessage();
    CHECK(atClient.data == "multi\nline|text");

    // cleanup is bounded (the listener thread wakes up every 500 ms)
    auto start = std::chrono::steady_clock::now();
    client.cleanup();
    host.cleanup();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(elapsed < 2000);
}

TEST(host_notices_when_client_leaves) {
    const int port = 18474;
    NetworkManager host;
    {
        NetworkManager client;
        CHECK(host.runHost(port));
        CHECK(client.runClient("127.0.0.1", port));
        CHECK(waitFor([&] { return host.isNetworkConnected(); }));
    } // client destroyed: connection closed
    CHECK(waitFor([&] { return !host.isNetworkConnected(); }));
}

TEST(client_rejects_bad_address_without_hanging) {
    NetworkManager client;
    CHECK(!client.runClient("not an ip", 18475));
    CHECK(!client.isNetworkConnected());
}

int main() {
    for (const auto& test : registry()) {
        int before = failures;
        test.body();
        std::printf("%s %s\n", failures == before ? "[ ok ]" : "[FAIL]", test.name);
    }
    std::printf("\n%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
