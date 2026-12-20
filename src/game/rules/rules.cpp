//
//  rules.cpp
//

#include "rules.hpp"

#include <queue>

namespace rules {

    Direction opposite(Direction direction) {
        return static_cast<Direction>((static_cast<int>(direction) + 2) % 4);
    }

    TileKind tileKindAt(int row, int col) {
        if (row == 0 || row == BOARD_ROWS - 1) return TileKind::BorderTopBottom;

        bool squareRow = (row % 2 == 1); // rows a pawn can stand on

        if (col == 0 || col == BOARD_COLS - 1) return squareRow ? TileKind::BorderLong : TileKind::BorderShort;
        if (col == P1_START_COL) return squareRow ? TileKind::P1Goal : TileKind::P1Blank;
        if (col == P2_START_COL) return squareRow ? TileKind::P2Goal : TileKind::P2Blank;

        bool pathCol = (col % 2 == 0);
        if (squareRow) return pathCol ? TileKind::Path : TileKind::VerticalWallSlot;
        return pathCol ? TileKind::HorizontalWallSlot : TileKind::Junction;
    }

    TileSize tileSize(TileKind kind) {
        switch (kind) {
            case TileKind::HorizontalWallSlot: return {33, 9};
            case TileKind::VerticalWallSlot:   return {9, 33};
            case TileKind::Path:               return {33, 33};
            case TileKind::P1Goal:
            case TileKind::P2Goal:             return {46, 33};
            case TileKind::Junction:           return {9, 9};
            case TileKind::P1Blank:
            case TileKind::P2Blank:            return {46, 9};
            case TileKind::BorderLong:         return {11, 33};
            case TileKind::BorderShort:        return {11, 9};
            case TileKind::BorderTopBottom:    return {23, 9};
        }
        return {0, 0};
    }

    static bool onBoard(size_t index) { return index < BOARD_TILES; }

    bool isVerticalWallSlot(size_t index) {
        return onBoard(index) && tileKindAt(rowOf(index), colOf(index)) == TileKind::VerticalWallSlot;
    }

    bool isWallSlot(size_t index) {
        if (!onBoard(index)) return false;
        TileKind kind = tileKindAt(rowOf(index), colOf(index));
        return kind == TileKind::VerticalWallSlot || kind == TileKind::HorizontalWallSlot;
    }

    bool isP1StartTile(size_t index) {
        int row = rowOf(index);
        return onBoard(index) && colOf(index) == P1_START_COL && row > 0 && row < BOARD_ROWS - 1;
    }

    bool isP2StartTile(size_t index) {
        int row = rowOf(index);
        return onBoard(index) && colOf(index) == P2_START_COL && row > 0 && row < BOARD_ROWS - 1;
    }

    int adjacentIndex(size_t index, Direction direction, int distance) {
        if (!onBoard(index)) return -1;
        int row = rowOf(index);
        int col = colOf(index);
        switch (direction) {
            case Direction::Up:    row -= distance; break;
            case Direction::Down:  row += distance; break;
            case Direction::Left:  col -= distance; break;
            case Direction::Right: col += distance; break;
        }
        if (row < 0 || row >= BOARD_ROWS || col < 0 || col >= BOARD_COLS) return -1;
        return static_cast<int>(toIndex(row, col));
    }

    WallPlacement wallTilesFor(size_t slotIndex) {
        WallPlacement placement;
        if (!isWallSlot(slotIndex)) return placement;

        bool vertical = isVerticalWallSlot(slotIndex);
        Direction along = vertical ? Direction::Down : Direction::Right;
        TileKind slotKind = vertical ? TileKind::VerticalWallSlot : TileKind::HorizontalWallSlot;

        int junction = adjacentIndex(slotIndex, along, 1);
        int secondSlot = adjacentIndex(slotIndex, along, 2);
        if (junction < 0 || secondSlot < 0) return placement;
        if (tileKindAt(rowOf(junction), colOf(junction)) != TileKind::Junction) return placement;
        if (tileKindAt(rowOf(secondSlot), colOf(secondSlot)) != slotKind) return placement;

        placement.valid = true;
        placement.tiles = { slotIndex, static_cast<size_t>(junction), static_cast<size_t>(secondSlot) };
        return placement;
    }

    // Squares a pawn can stand on: odd rows, and cols 1, 2, 4, .., 18, 19.
    static bool isSquare(int row, int col) {
        if (row <= 0 || row >= BOARD_ROWS - 1 || row % 2 == 0) return false;
        return col == P1_START_COL || col == P2_START_COL || (col >= 2 && col <= P2_START_COL - 1 && col % 2 == 0);
    }

    // Maps a tile (e.g. a pawn caught between squares) to the square it belongs to.
    static size_t nearestSquare(size_t index) {
        int row = rowOf(index);
        int col = colOf(index);
        if (row % 2 == 0) row = (row == 0) ? 1 : row - 1;
        if (col <= P1_START_COL) col = P1_START_COL;
        else if (col >= P2_START_COL) col = P2_START_COL;
        else if (col % 2 == 1) col -= 1;
        return toIndex(row, col);
    }

    // Neighbouring square in `direction` if no wall is in the way, otherwise -1.
    static int stepTo(const std::vector<bool>& walkable, int row, int col, Direction direction) {
        int nextRow = row, nextCol = col;
        int gapRow = -1, gapCol = -1; // the tile between the two squares, if any

        switch (direction) {
            case Direction::Up:   nextRow = row - 2; gapRow = row - 1; gapCol = col; break;
            case Direction::Down: nextRow = row + 2; gapRow = row + 1; gapCol = col; break;
            case Direction::Left:
            case Direction::Right: {
                int sign = (direction == Direction::Right) ? 1 : -1;
                // start columns sit right next to the first/last path column
                bool besideStart = (col + sign == P1_START_COL) || (col + sign == P2_START_COL) ||
                                   col == P1_START_COL || col == P2_START_COL;
                if (besideStart) {
                    nextCol = col + sign;
                } else {
                    nextCol = col + 2 * sign;
                    gapRow = row;
                    gapCol = col + sign;
                }
                break;
            }
        }

        if (!isSquare(nextRow, nextCol)) return -1;
        if (gapRow >= 0 && !walkable[toIndex(gapRow, gapCol)]) return -1;
        if (!walkable[toIndex(nextRow, nextCol)]) return -1;
        return static_cast<int>(toIndex(nextRow, nextCol));
    }

    bool hasPathToColumn(const std::vector<bool>& walkable, size_t startIndex, int goalCol) {
        if (walkable.size() != BOARD_TILES || !onBoard(startIndex)) return false;

        std::vector<bool> visited(BOARD_TILES, false);
        std::queue<size_t> frontier;

        size_t start = nearestSquare(startIndex);
        visited[start] = true;
        frontier.push(start);

        while (!frontier.empty()) {
            size_t current = frontier.front();
            frontier.pop();
            if (colOf(current) == goalCol) return true;

            for (Direction direction : {Direction::Up, Direction::Right, Direction::Down, Direction::Left}) {
                int next = stepTo(walkable, rowOf(current), colOf(current), direction);
                if (next >= 0 && !visited[next]) {
                    visited[next] = true;
                    frontier.push(static_cast<size_t>(next));
                }
            }
        }
        return false;
    }

    bool canPlaceWall(const std::vector<bool>& walkable, size_t slotIndex, size_t player1Index, size_t player2Index) {
        if (walkable.size() != BOARD_TILES) return false;

        WallPlacement placement = wallTilesFor(slotIndex);
        if (!placement.valid) return false;
        for (size_t tile : placement.tiles) {
            if (!walkable[tile]) return false; // overlaps or crosses another wall
        }

        std::vector<bool> afterPlacement = walkable;
        for (size_t tile : placement.tiles) afterPlacement[tile] = false;

        return hasPathToColumn(afterPlacement, player1Index, P2_START_COL) &&
               hasPathToColumn(afterPlacement, player2Index, P1_START_COL);
    }
}
