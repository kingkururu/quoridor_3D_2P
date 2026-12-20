//
//  tilemap.hpp
//
//

#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <SFML/Graphics.hpp>

#include "log.hpp"
#include "rules.hpp"


class Tile {
public:
    // Constructor with position, scale, texture, and a texture rect (to support tilesets)
    explicit Tile(sf::Vector2f scale, std::weak_ptr<sf::Texture> texture, sf::IntRect textureRect, bool walkableState = true); 
    sf::Sprite& getTileSprite() const { return *tileSprite; } 

    sf::IntRect const getTextureRect() const { return textureRect; }
 
    bool getWalkable() const { return walkableState; }
    void setWalkable(bool walkableState) { this->walkableState = walkableState; }

    bool getVisibleState() const { return visibleState; }
    void setVisibleState(bool visibleState) { this->visibleState = visibleState; }
   
    
    // making copies for use in tilemap
    virtual std::unique_ptr<Tile> clone() const {
        return std::unique_ptr<Tile>(new Tile(*this)); // Create a new instance with the same properties
    }
    virtual ~Tile() {} 
    Tile(const Tile& other); 

private:
    sf::Vector2f position {};
    std::unique_ptr<sf::Sprite> tileSprite {};
    sf::Vector2f scale {};
    std::weak_ptr<sf::Texture> texture;
    sf::IntRect textureRect {};   // Texture portion for this tile
    bool walkableState {};
    bool visibleState {};
};

// The Quoridor board. Which tile goes where is decided by rules::tileKindAt.
class BoardTileMap : public sf::Drawable {
public:
    explicit BoardTileMap(std::array<std::shared_ptr<Tile>, 11> tileTypesArr, size_t rowsTotal, size_t colsTotal);
    bool getVisibleState() const { return true; } // entire board, not each tiles
    std::shared_ptr<Tile>& getTile(size_t index);
    size_t getTileMapNumber() const { return tiles.size(); } // number of tiles in the board (399)

    // throws std::out_of_range if the position is outside the board
    size_t getTileIndex(sf::Vector2f position) const;
    // same as getTileIndex, without throwing
    std::optional<size_t> findTileIndex(sf::Vector2f position) const;

    std::vector<size_t> getTilesInRect(const sf::FloatRect& area) const; // tiles overlapping area
    sf::Vector2f getTileCenter(size_t index) const;
    std::vector<bool> getWalkableGrid() const; // one entry per tile, for rules::canPlaceWall

    bool isGreyTile(size_t index) const; // a tile where a wall can start
    bool isVerticalWallTile(size_t index) const;
    bool isP1StartTile(size_t index) const;
    bool isP2StartTile(size_t index) const;

private:
    std::array<std::shared_ptr<Tile>, rules::BOARD_TILES> tiles; // board with 19 x 21 tiles including walls
    std::array<std::shared_ptr<Tile>, 11> tileTypesArr; // indexed by rules::TileKind

    // pixel edges of the grid: rowEdges[r] is the top of row r (rowEdges[BOARD_ROWS] is the bottom),
    // colEdges[r][c] is the left of column c in row r
    std::array<float, rules::BOARD_ROWS + 1> rowEdges {};
    std::array<std::array<float, rules::BOARD_COLS + 1>, rules::BOARD_ROWS> colEdges {};

    static constexpr float START_X = -15.0f; // board position inside the middle view
    static constexpr float START_Y = 32.0f;

    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
};
