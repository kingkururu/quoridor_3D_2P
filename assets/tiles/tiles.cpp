#include "tiles.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

Tile::Tile(sf::Vector2f scale, std::weak_ptr<sf::Texture> texture, sf::IntRect textureRect, 
           std::weak_ptr<sf::Uint8[]> bitmask, bool walkableState)
    : scale(scale), texture(texture), textureRect(textureRect), bitmask(bitmask), walkableState(walkableState) {
    
    try {
        tileSprite = std::make_unique<sf::Sprite>(); // Use unique_ptr for tileSprite

        if (auto sharedTexture = texture.lock()) {
            sf::Vector2u textureSize = sharedTexture->getSize(); 
            if (textureSize.x == 0 || textureSize.y == 0) {
                throw std::runtime_error("Loaded tile texture has size 0");
            }

            tileSprite->setTexture(*sharedTexture); // Set the texture
            tileSprite->setScale(scale); // Set the scale
            tileSprite->setTextureRect(textureRect); // Set the texture rectangle
            visibleState = true;

        } else {
            throw std::runtime_error("Tile texture is not available");
        }
    } catch (const std::exception& e) {
        log_error(e.what()); // Log any exceptions that occur
    }
}

// Custom copy constructor
Tile::Tile(const Tile& other)
    : position(other.position), scale(other.scale),
      texture(other.texture), textureRect(other.textureRect),
      bitmask(other.bitmask), walkableState(other.walkableState) {

    // Create a new sprite with the same texture and scale
    tileSprite = std::make_unique<sf::Sprite>();

    // Check if the texture is still valid
    if (auto texturePtr = other.texture.lock()) {
        // Set the texture and texture rectangle for the new sprite
        tileSprite->setTexture(*texturePtr);
        tileSprite->setTextureRect(other.textureRect);
        tileSprite->setScale(scale); // Apply the scale
        tileSprite->setPosition(other.tileSprite->getPosition()); // Copy the position if needed
        visibleState = true;
    } else {
        throw std::runtime_error("Texture for copied tile is not available");
    }
}
 
TileMap::TileMap(std::shared_ptr<Tile>* tileTypesArray, unsigned int tileTypesNumber, size_t tileMapWidth, size_t tileMapHeight, float tileWidth, float tileHeight, std::filesystem::path filePath, sf::Vector2f tileMapPosition) 
    : tileTypesNumber(tileTypesNumber), tileMapWidth(tileMapWidth), tileMapHeight(tileMapHeight), tileWidth(tileWidth), tileHeight(tileHeight), tileMapPosition(tileMapPosition) {

    try{
        tiles.reserve( tileMapWidth * tileMapHeight ); 

        std::ifstream fileStream(filePath);
        
        if (!fileStream.is_open()) {
            throw std::runtime_error("Unable to open file: " + filePath.string());
        }

        std::string line;
        unsigned int currentY = 0; // Track the current row

        while (std::getline(fileStream, line) && currentY < tileMapHeight) {
            std::istringstream lineStream(line);
            std::string tileIndexStr;
            unsigned int currentX = 0; // Track the current column

            while (lineStream >> tileIndexStr && currentX < tileMapWidth) {
                unsigned int tileIndex = std::stoul(tileIndexStr); // Convert to unsigned int
                
                if (tileIndex < tileTypesNumber) {
                    auto tile = tileTypesArray[tileIndex]->clone();
                    tile->getTileSprite().setPosition(tileMapPosition.x + currentX * tileWidth, tileMapPosition.y + currentY * tileHeight); 
                    tiles.emplace_back(std::move(tile));
                    
                } else {
                    throw std::out_of_range("Tile index out of bounds: " + std::to_string(tileIndex));
                }
                currentX++; // Increment column index
            } 
            currentY++; // Increment row index
        }

        fileStream.close();

        log_info("Tile map initialized successfully");
    } catch (const std::exception& e) {
        log_warning("Error in making tilemap: " + std::string(e.what()));
    }
}

BoardTileMap::BoardTileMap(std::array<std::shared_ptr<Tile>, 11> tileTypesArr, size_t rowsTotal, size_t colsTotal)
    : tileTypesArr(tileTypesArr) {
    if (rowsTotal != rules::BOARD_ROWS || colsTotal != rules::BOARD_COLS) {
        log_error("Board size in config.yaml (" + std::to_string(rowsTotal) + "x" + std::to_string(colsTotal) +
                  ") does not match the board layout; using " + std::to_string(rules::BOARD_ROWS) + "x" + std::to_string(rules::BOARD_COLS));
    }

    float currentY = START_Y;
    for (int row = 0; row < rules::BOARD_ROWS; ++row) {
        float currentX = START_X;
        float maxRowHeight = 0.0f; // the tallest tile in this row decides where the next row starts
        rowEdges[row] = currentY;

        for (int col = 0; col < rules::BOARD_COLS; ++col) {
            rules::TileKind kind = rules::tileKindAt(row, col);
            rules::TileSize size = rules::tileSize(kind);
            size_t index = rules::toIndex(row, col);

            colEdges[row][col] = currentX;
            const auto& tileType = tileTypesArr[static_cast<int>(kind)];
            if (tileType) {
                tiles[index] = tileType->clone();
                tiles[index]->getTileSprite().setPosition(currentX, currentY);
            }

            currentX += size.width;
            maxRowHeight = std::max(maxRowHeight, static_cast<float>(size.height));
        }
        colEdges[row][rules::BOARD_COLS] = currentX;
        currentY += maxRowHeight;
    }
    rowEdges[rules::BOARD_ROWS] = currentY;

    log_info("Boardtilemap initialized");
}

void TileMap::draw(sf::RenderTarget& target, sf::RenderStates states) const {
    for (const auto& tile : tiles) {
        if (tile && tile->getVisibleState()) target.draw(tile->getTileSprite(), states);
    }
}

// Add a tile to the map at the specified grid position (x, y)
void TileMap::addTile(unsigned int x, unsigned int y, std::unique_ptr<Tile> tile) {
    try{
        if (x >= tileMapWidth || y >= tileMapHeight) {
            throw std::out_of_range("Tile position out of bounds: (" + std::to_string(x) + ", " + std::to_string(y) + ")");
        }

        // Calculate the index in the tiles vector
        unsigned int index = y * tileMapWidth + x;

        // Ensure the tile is valid (not nullptr)
        if (!tile) {
            throw std::runtime_error("Attempted to add a null tile.");
        }

        // Move the tile into the tiles vector at the calculated index
        tiles[index] = std::move(tile);

        // Optionally set the position of the tile if the Tile class has a method for that
        tiles[index]->getTileSprite().setPosition(tileMapPosition.x + x * tileWidth, tileMapPosition.y + y * tileHeight);
    } catch (const std::exception& e) {
        log_error(e.what()); // Log any exceptions that occur
    }
}

std::unique_ptr<Tile>& TileMap::getTile(size_t index) {
    if (index < tiles.size()) {
        return tiles[index]; // Return the tile at the specified index
    } else {
        // Handle the case where the index is out of bounds, throw an exception or return a nullptr
        throw std::out_of_range("Index is out of range in getTile");
    }
}

std::shared_ptr<Tile>& BoardTileMap::getTile(size_t index) {
    if (index < tiles.size()) return tiles[index];
    throw std::out_of_range("Index is out of range in getTile");
}

void BoardTileMap::draw(sf::RenderTarget& target, sf::RenderStates states) const {
    for (const auto& tile : tiles) {
        if (tile && tile->getVisibleState()) target.draw(tile->getTileSprite(), states);
    }
}

size_t BoardTileMap::getTileIndex(sf::Vector2i position) const {
    return getTileIndex(sf::Vector2f(static_cast<float>(position.x), static_cast<float>(position.y)));
}

size_t BoardTileMap::getTileIndex(sf::Vector2f position) const {
    if (auto index = findTileIndex(position)) return *index;
    throw std::out_of_range("Position is outside the board: " + std::to_string(position.x) + ", " + std::to_string(position.y));
}

std::optional<size_t> BoardTileMap::findTileIndex(sf::Vector2f position) const {
    auto upper = std::upper_bound(rowEdges.begin(), rowEdges.end(), position.y);
    if (upper == rowEdges.begin() || upper == rowEdges.end()) return std::nullopt;
    int row = static_cast<int>(upper - rowEdges.begin()) - 1;

    const auto& edges = colEdges[row];
    upper = std::upper_bound(edges.begin(), edges.end(), position.x);
    if (upper == edges.begin() || upper == edges.end()) return std::nullopt;
    int col = static_cast<int>(upper - edges.begin()) - 1;

    return rules::toIndex(row, col);
}

std::vector<size_t> BoardTileMap::getTilesInRect(const sf::FloatRect& area) const {
    std::vector<size_t> result;
    float right = area.left + area.width;
    float bottom = area.top + area.height;

    for (int row = 0; row < rules::BOARD_ROWS; ++row) {
        if (rowEdges[row + 1] <= area.top || rowEdges[row] >= bottom) continue;
        for (int col = 0; col < rules::BOARD_COLS; ++col) {
            if (colEdges[row][col + 1] <= area.left || colEdges[row][col] >= right) continue;
            result.push_back(rules::toIndex(row, col));
        }
    }
    return result;
}

sf::Vector2f BoardTileMap::getTileCenter(size_t index) const {
    if (index >= tiles.size()) return {0.0f, 0.0f};
    int row = rules::rowOf(index);
    int col = rules::colOf(index);
    return { (colEdges[row][col] + colEdges[row][col + 1]) / 2.0f, (rowEdges[row] + rowEdges[row + 1]) / 2.0f };
}

std::vector<bool> BoardTileMap::getWalkableGrid() const {
    std::vector<bool> walkable(tiles.size(), false);
    for (size_t i = 0; i < tiles.size(); ++i) walkable[i] = tiles[i] && tiles[i]->getWalkable();
    return walkable;
}

bool BoardTileMap::isGreyTile(size_t index) const { return rules::wallTilesFor(index).valid; }
bool BoardTileMap::isVerticalWallTile(size_t index) const { return rules::isVerticalWallSlot(index); }
bool BoardTileMap::isP1StartTile(size_t index) const { return rules::isP1StartTile(index); }
bool BoardTileMap::isP2StartTile(size_t index) const { return rules::isP2StartTile(index); }
