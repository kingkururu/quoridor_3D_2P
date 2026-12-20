//
//  rules.hpp
//
//  Board layout and Quoridor rules. This file has no SFML dependency so the
//  rules can be unit tested without a window.
//
//  The board is a 19 x 21 grid of tiles (rows x columns), border included:
//
//    row 0 and row 18          border (top / bottom)
//    col 0 and col 20          border (left / right)
//    odd rows (1, 3, .., 17)   the 9 rows of squares a pawn can stand on
//    even rows (2, 4, .., 16)  the gaps between those rows (horizontal walls)
//
//  Inside a row of squares: col 1 is player 1's start/goal column, col 19 is
//  player 2's start/goal column, even cols 2..18 are path squares and odd
//  cols 3..17 are the gaps between them (vertical walls).
//

#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace rules {

    constexpr int BOARD_ROWS = 19;
    constexpr int BOARD_COLS = 21;
    constexpr size_t BOARD_TILES = BOARD_ROWS * BOARD_COLS;

    constexpr int P1_START_COL = 1;               // blue starts here and must reach P2_START_COL
    constexpr int P2_START_COL = BOARD_COLS - 2;  // red starts here and must reach P1_START_COL

    // The values match the order of the tile types in the board's tile set
    // (gamePlayScene::boardTiles), so a kind can be used as an index into it.
    enum class TileKind : int {
        HorizontalWallSlot = 0, // 33 x 9
        VerticalWallSlot   = 1, // 9 x 33
        Path               = 2, // 33 x 33
        P1Goal             = 3, // 46 x 33, player 1 start column
        P2Goal             = 4, // 46 x 33, player 2 start column
        Junction           = 5, // 9 x 9, where a horizontal and a vertical gap cross
        P1Blank            = 6, // 46 x 9, gap inside player 1's start column
        P2Blank            = 7, // 46 x 9, gap inside player 2's start column
        BorderLong         = 8, // 11 x 33
        BorderShort        = 9, // 11 x 9
        BorderTopBottom    = 10 // 23 x 9
    };

    struct TileSize { int width; int height; };

    enum class Direction : int { Up = 0, Right = 1, Down = 2, Left = 3 };

    Direction opposite(Direction direction);

    TileKind tileKindAt(int row, int col);
    TileSize tileSize(TileKind kind);

    inline int rowOf(size_t index) { return static_cast<int>(index) / BOARD_COLS; }
    inline int colOf(size_t index) { return static_cast<int>(index) % BOARD_COLS; }
    inline size_t toIndex(int row, int col) { return static_cast<size_t>(row * BOARD_COLS + col); }

    // A tile where the mouse can start a wall (a wall covers slot, junction, slot).
    bool isWallSlot(size_t index);
    bool isVerticalWallSlot(size_t index);
    bool isP1StartTile(size_t index);
    bool isP2StartTile(size_t index);

    // Index of the tile `distance` tiles away in `direction`, or -1 if that is off the board.
    int adjacentIndex(size_t index, Direction direction, int distance);

    struct WallPlacement {
        bool valid = false;
        std::array<size_t, 3> tiles {}; // slot, junction, slot
    };

    // The three tiles a wall starting at `slotIndex` covers. A vertical wall
    // goes down from the slot, a horizontal wall goes right. `valid` is false
    // if the wall would leave the board.
    WallPlacement wallTilesFor(size_t slotIndex);

    // `walkable` holds one entry per board tile (BOARD_TILES entries); false
    // means a border or a placed wall. Returns true if a pawn standing on
    // `startIndex` can reach any square in column `goalCol`.
    bool hasPathToColumn(const std::vector<bool>& walkable, size_t startIndex, int goalCol);

    // Quoridor's wall rule: the wall must fit on free tiles and must leave both
    // players at least one path to their goal.
    bool canPlaceWall(const std::vector<bool>& walkable, size_t slotIndex, size_t player1Index, size_t player2Index);
}
