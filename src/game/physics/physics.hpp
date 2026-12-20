#pragma once

#include <cmath>
#include <memory>
#include <vector>
#include <SFML/Graphics.hpp>

#include "sprites.hpp"
#include "tiles.hpp"


namespace physics{

    // moving object
    // every movement function takes the frame's delta time (seconds) first

    sf::Vector2f moveLeft(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f acceleration = {1.0f, 1.0f});
    sf::Vector2f moveRight(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f acceleration = {1.0f, 1.0f});
    sf::Vector2f moveUp(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f acceleration = {1.0f, 1.0f});
    sf::Vector2f moveDown(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f acceleration = {1.0f, 1.0f});

    template<typename SpriteType, typename MoveFunc>
    void spriteMover(std::unique_ptr<SpriteType>& sprite, const MoveFunc& moveFunc, float deltaTime) {
        sprite->changePosition(moveFunc(deltaTime, sprite->getSpeed(), sprite->getSpritePos(), sprite->getAcceleration()));
        sprite->updatePos();
    }

    // specific to board tilemap
    struct TilemapLookup {
        float minX, minY, maxX, maxY;
        float tileWidth, tileHeight;
        int gridWidth, gridHeight;
        std::vector<std::vector<std::shared_ptr<Tile>>> spatialGrid;
        std::vector<std::shared_ptr<Tile>> allTiles;
    };

    // walls
    void initializeTilemapLookup(std::unique_ptr<BoardTileMap>& tileMap, TilemapLookup& lookup);
    std::shared_ptr<Tile> fastTileLookup(const TilemapLookup& lookup, float worldX, float worldY);
    bool isPointInTile(const std::shared_ptr<Tile>& tile, float worldX, float worldY);
    // screenSize is the size of the view the 3D image is drawn in
    void calculateRayCast3d(std::unique_ptr<Player>& player, std::unique_ptr<BoardTileMap>& tileMap, sf::VertexArray& lines, sf::VertexArray& wallLine, sf::Vector2f screenSize);

    // rescale sprite for 3D rendering
    void calculateSprite3D(std::unique_ptr<Sprite>& sprite, std::unique_ptr<Player>& player, std::unique_ptr<BoardTileMap>& tileMap, bool& blockedView, sf::Vector2f screenSize);
    bool checkLineOfSightWithTileMap(sf::Vector2f start, sf::Vector2f end, std::unique_ptr<BoardTileMap>& tileMap);

    bool boundingBoxCollision(const sf::Vector2f &position1, const sf::Vector2f& size1, const sf::Vector2f &position2, const sf::Vector2f& size2);

    // true when the point (e.g. the mouse position) is inside the sprite's bounds
    template<typename SpritePtr>
    bool collisionHelper(const SpritePtr& sprite, sf::Vector2f point) {
        if (!sprite) return false;
        sf::FloatRect bounds = sprite->returnSpritesShape().getGlobalBounds();
        sf::Vector2f position = sprite->getSpritePos();
        if (sprite->isCentered()) position -= sf::Vector2f{bounds.width / 2, bounds.height / 2};
        return boundingBoxCollision(position, {bounds.width, bounds.height}, point, {1.0f, 1.0f});
    }
}
