#include "physics.hpp"

#include <algorithm>

namespace physics {
    // spatial lookup of the board tiles used by the raycaster (built on first use)
    static TilemapLookup lookup;

    // moving x or y positions based on directions
    sf::Vector2f moveLeft(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f /*acceleration*/){
        return { originalPos.x -= speed * deltaTime, originalPos.y };
    }
    sf::Vector2f moveRight(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f /*acceleration*/){
        return { originalPos.x += speed * deltaTime, originalPos.y };
    }
    sf::Vector2f moveUp(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f /*acceleration*/){
        return { originalPos.x, originalPos.y -= speed * deltaTime };
    }
    sf::Vector2f moveDown(float deltaTime, float speed, sf::Vector2f originalPos, sf::Vector2f /*acceleration*/){
        return { originalPos.x, originalPos.y += speed * deltaTime};
    }

    void calculateRayCast3d(std::unique_ptr<Player>& player, std::unique_ptr<BoardTileMap>& tileMap, sf::VertexArray& lines, sf::VertexArray& wallLine, sf::Vector2f screenSize) {
        if(!player || !tileMap){
            log_error("tile or player is not initialized");
            return;
        }

        float startX = player->getSpritePos().x;
        float startY = player->getSpritePos().y;
        float playerAngle = player->getHeadingAngle() * 3.14159f / 180.0f; // Convert to radians once

        size_t itCount = Constants::RAYS_NUM / 2;
        float screenWidth = screenSize.x;
        float screenHeight = screenSize.y;
        float centerY = screenHeight * 0.5f;

        const float wallHeightScale = 2500.0f;
        float angleStep = Constants::FOV / static_cast<float>(itCount) * 3.14159f / 180.0f; // Convert to radians
        const float maxRayDistance = 1000.0f;
        const float stepSize = 1.0f;
        const float maxSteps = maxRayDistance / stepSize;

        static bool lookupInitialized = false;
        if (!lookupInitialized) {
            initializeTilemapLookup(tileMap, lookup);
            lookupInitialized = true;
        }

        wallLine.clear();
        wallLine.setPrimitiveType(sf::Quads);
        lines.clear();
        lines.setPrimitiveType(sf::Lines);
        lines.resize(2 * itCount);

        float sliceWidth = screenWidth / static_cast<float>(itCount);

        // Pre-calculate brightness lookup table
        const float maxDistance = 100.0f;
        const int brightnessLevels = 256;
        static std::array<sf::Color, brightnessLevels> brightnessLUT;
        static bool lutInitialized = false;
        if (!lutInitialized) {
            for (int i = 0; i < brightnessLevels; ++i) {
                float distance = (i / float(brightnessLevels - 1)) * maxDistance;
                float brightnessFactor = std::max(0.2f, 1.0f - (distance / maxDistance));
                brightnessLUT[i] = sf::Color(
                    Constants::WALL_COLOR.r * brightnessFactor,
                    Constants::WALL_COLOR.g * brightnessFactor,
                    Constants::WALL_COLOR.b * brightnessFactor
                );
            }
            lutInitialized = true;
        }

        for (size_t i = 0; i < itCount; ++i) {
            float angleOffset = (i - itCount * 0.5f) * angleStep;
            float rayAngle = playerAngle + angleOffset;
        
            // Use fast trigonometry
            float dirX = std::cos(rayAngle);
            float dirY = std::sin(rayAngle);

            float rayX = startX;
            float rayY = startY;
            float rayDistance = 0.0f;
            int steps = 0;

            // DDA-style raycasting with larger steps when far from walls
            while (steps < maxSteps) {
                // Adaptive step size - use larger steps when far from obstacles
                float currentStepSize = stepSize;
                if (steps > 10) currentStepSize = stepSize * 2.0f; // Double step size for distant checks

                rayX += dirX * currentStepSize;
                rayY += dirY * currentStepSize;
                rayDistance += currentStepSize;
                steps++;

                // Fast tile lookup using spatial grid
                auto hitTile = fastTileLookup(lookup, rayX, rayY);
                
                if (!hitTile) break; // Out of bounds

                if (!hitTile->getWalkable()) {
                    // Hit a wall - do precision check if we used large steps
                    if (currentStepSize > stepSize) {
                        // Step back and do precision check
                        rayX -= dirX * currentStepSize;
                        rayY -= dirY * currentStepSize;
                        rayDistance -= currentStepSize;
                        
                        // Precision steps
                        while (rayDistance < maxRayDistance) {
                            rayX += dirX * stepSize;
                            rayY += dirY * stepSize;
                            rayDistance += stepSize;
                            
                            auto precisionTile = fastTileLookup(lookup, rayX, rayY);
                            if (!precisionTile || !precisionTile->getWalkable()) break;
                        }
                    }

                    // Store raycasting lines for debugging
                    lines[2 * i].position = sf::Vector2f(startX, startY);
                    lines[2 * i + 1].position = sf::Vector2f(rayX, rayY);
                    lines[2 * i].color = sf::Color::Red;
                    lines[2 * i + 1].color = sf::Color::Red;

                    // Correct fish-eye effect
                    float correctedDistance = rayDistance * std::cos(rayAngle - playerAngle);
                    correctedDistance = std::max(1.0f, correctedDistance);

                    // Compute projected wall height
                    float wallHeight = wallHeightScale / correctedDistance;

                    // Compute screen position for this wall slice
                    float screenX = i * sliceWidth;
                    float wallTopY = centerY - wallHeight * 0.5f;
                    float wallBottomY = centerY + wallHeight * 0.5f;

                    // Fast brightness lookup
                    int lutIndex = std::min(brightnessLevels - 1, static_cast<int>((correctedDistance / maxDistance) * brightnessLevels));
                    sf::Color wallColor = brightnessLUT[lutIndex];

                    // Define quad vertices for the wall slice
                    wallLine.append(sf::Vertex(sf::Vector2f(screenX, wallTopY), wallColor));
                    wallLine.append(sf::Vertex(sf::Vector2f(screenX + sliceWidth, wallTopY), wallColor));
                    wallLine.append(sf::Vertex(sf::Vector2f(screenX + sliceWidth, wallBottomY), wallColor));
                    wallLine.append(sf::Vertex(sf::Vector2f(screenX, wallBottomY), wallColor));
                    
                    break; // Ray hit wall, move to next ray
                }
            }
        }
    }

    void initializeTilemapLookup(std::unique_ptr<BoardTileMap>& tileMap, TilemapLookup& lookup) {
        lookup.allTiles.clear();

        size_t num = tileMap->getTileMapNumber(); 

        lookup.allTiles.reserve(num);
        
        // Calculate bounds and collect tiles
        bool first = true;
        for (size_t i = 0; i < num; ++i) {
            auto tile = tileMap->getTile(i);
            if (tile) {
                lookup.allTiles.push_back(tile);
                sf::Vector2f pos = tile->getTileSprite().getPosition();
                sf::Vector2f scale = tile->getTileSprite().getScale();
                sf::IntRect rect = tile->getTextureRect();
                
                float tileWidth = rect.width * scale.x;
                float tileHeight = rect.height * scale.y;
                
                if (first) {
                    lookup.minX = pos.x;
                    lookup.minY = pos.y;
                    lookup.maxX = pos.x + tileWidth;
                    lookup.maxY = pos.y + tileHeight;
                    lookup.tileWidth = tileWidth;
                    lookup.tileHeight = tileHeight;
                    first = false;
                } else {
                    lookup.minX = std::min(lookup.minX, pos.x);
                    lookup.minY = std::min(lookup.minY, pos.y);
                    lookup.maxX = std::max(lookup.maxX, pos.x + tileWidth);
                    lookup.maxY = std::max(lookup.maxY, pos.y + tileHeight);
                }
            }
        }
        
        // Create spatial grid for faster lookups
        const int gridResolution = 32; // Adjust based on tile density
        lookup.gridWidth = gridResolution;
        lookup.gridHeight = gridResolution;
        lookup.spatialGrid.resize(gridResolution * gridResolution);
        
        float cellWidth = (lookup.maxX - lookup.minX) / gridResolution;
        float cellHeight = (lookup.maxY - lookup.minY) / gridResolution;
        
        // Populate spatial grid
        for (auto& tile : lookup.allTiles) {
            sf::Vector2f pos = tile->getTileSprite().getPosition();
            sf::Vector2f scale = tile->getTileSprite().getScale();
            sf::IntRect rect = tile->getTextureRect();
            
            float tileWidth = rect.width * scale.x;
            float tileHeight = rect.height * scale.y;
            
            // Find which grid cells this tile overlaps
            int startX = std::max(0, static_cast<int>((pos.x - lookup.minX) / cellWidth));
            int endX = std::min(gridResolution - 1, static_cast<int>((pos.x + tileWidth - lookup.minX) / cellWidth));
            int startY = std::max(0, static_cast<int>((pos.y - lookup.minY) / cellHeight));
            int endY = std::min(gridResolution - 1, static_cast<int>((pos.y + tileHeight - lookup.minY) / cellHeight));
            
            for (int y = startY; y <= endY; ++y) {
                for (int x = startX; x <= endX; ++x) lookup.spatialGrid[y * gridResolution + x].push_back(tile);
            }
        }
    }

    // Optimized point-in-tile check with early termination
    bool isPointInTile(const std::shared_ptr<Tile>& tile, float worldX, float worldY) {
        sf::Vector2f tilePos = tile->getTileSprite().getPosition();
        
        if (worldX < tilePos.x || worldY < tilePos.y) return false;        // Early rejection tests
        
        sf::Vector2f tileScale = tile->getTileSprite().getScale();
        sf::IntRect textureRect = tile->getTextureRect();
        
        float tileWidth = textureRect.width * tileScale.x;
        float tileHeight = textureRect.height * tileScale.y;
        
        return (worldX < tilePos.x + tileWidth && worldY < tilePos.y + tileHeight);
    }

    std::shared_ptr<Tile> fastTileLookup(const TilemapLookup& lookup, float worldX, float worldY) {
        // Fast bounds check
        if (worldX < lookup.minX || worldX > lookup.maxX || worldY < lookup.minY || worldY > lookup.maxY) return nullptr;
        
        // Find grid cell
        int gridX = static_cast<int>((worldX - lookup.minX) / (lookup.maxX - lookup.minX) * lookup.gridWidth);
        int gridY = static_cast<int>((worldY - lookup.minY) / (lookup.maxY - lookup.minY) * lookup.gridHeight);
        
        gridX = std::clamp(gridX, 0, lookup.gridWidth - 1);
        gridY = std::clamp(gridY, 0, lookup.gridHeight - 1);
        
        int cellIndex = gridY * lookup.gridWidth + gridX;
        
        // Check tiles in this grid cell
        for (const auto& tile : lookup.spatialGrid[cellIndex]) {
            if (isPointInTile(tile, worldX, worldY)) return tile;
        }
        return nullptr;
    }

    void calculateSprite3D(std::unique_ptr<Sprite>& sprite, std::unique_ptr<Player>& player, std::unique_ptr<BoardTileMap>& tileMap, bool& blockedView, sf::Vector2f screenSize) {
        if (!sprite || !player || !tileMap) {
            log_error("sprite, player, or tilemap is not initialized");
            return;
        }

        // Get positions
        sf::Vector2f playerPos = player->getSpritePos();
        sf::Vector2f spritePos = sprite->getSpritePos();
        
        // Calculate distance from player to sprite
        float deltaX = spritePos.x - playerPos.x;
        float deltaY = spritePos.y - playerPos.y;
        float distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);
        
        // Early exit if sprite is too far away
        const float maxVisibleDistance = 800.0f;
        if (distance > maxVisibleDistance) {
            sprite->setVisibleState(false);
            return;
        }
        
        // Perform line-of-sight check using BoardTileMap
        bool hasLineOfSight = checkLineOfSightWithTileMap(playerPos, spritePos, tileMap);
        blockedView = !hasLineOfSight;
        
        // Calculate angle from player to sprite
        float playerAngle = player->getHeadingAngle() * 3.14159f / 180.0f;
        float spriteAngle = std::atan2(deltaY, deltaX);
        float angleDiff = spriteAngle - playerAngle;
        
        // Normalize angle difference to [-π, π]
        while (angleDiff > 3.14159f) angleDiff -= 2.0f * 3.14159f;
        while (angleDiff < -3.14159f) angleDiff += 2.0f * 3.14159f;
        
        // Check if sprite is within field of view
        float fovRadians = Constants::FOV * 3.14159f / 180.0f;
        if (std::abs(angleDiff) > fovRadians * 0.5f) {
            sprite->setVisibleState(false);
            return;
        }
        
        // Sprite is visible - calculate 3D properties
        sprite->setVisibleState(true);
        
        // Distance-based scaling (similar to wall height calculation)
        const float baseSpriteScale = 1.0f;
        const float scaleDistance = 100.0f; // Distance at which sprite appears at base scale
        float scale3D = baseSpriteScale * (scaleDistance / std::max(1.0f, distance));
        
        // Clamp scaling to reasonable bounds
        scale3D = std::clamp(scale3D, 0.1f, 5.0f);
        
        // Apply corrected distance for fish-eye effect 
        float correctedDistance = distance * std::cos(angleDiff);
        float correctedScale = baseSpriteScale * (scaleDistance / std::max(1.0f, correctedDistance));
        correctedScale = std::clamp(correctedScale, 0.1f, 5.0f);
        
        // Set the sprite scale
        sprite->returnSpritesShape().setScale(correctedScale, correctedScale);
        
        // Calculate screen position for 3D effect
        float screenWidth = screenSize.x;
        float screenHeight = screenSize.y;
        
        // Project sprite position to screen coordinates
        float screenX = (screenWidth * 0.5f) + (angleDiff / (fovRadians * 0.5f)) * (screenWidth * 0.5f);
        
        // Calculate vertical position - center sprite vertically on screen
        float spriteHeight = sprite->returnSpritesShape().getGlobalBounds().height;
        float screenY = (screenHeight * 0.5f) - (spriteHeight * 0.5f); // Center vertically
        
        // Set screen position
        sf::Vector2f screenPosition(screenX - spriteHeight * 0.5f, screenY);
        sprite->setScreenPosition(screenPosition);
        sprite->returnSpritesShape().setPosition(sprite->getScreenPosition());
        
        // Apply distance-based brightness by darkening with black tint
        float brightnessFactor = std::max(0.3f, 1.0f - (distance / maxVisibleDistance));
        sf::Uint8 colorValue = static_cast<sf::Uint8>(255 * brightnessFactor);
        sprite->returnSpritesShape().setColor(sf::Color(colorValue, colorValue, colorValue, 255));
    }

    // Updated helper function for line-of-sight checking using BoardTileMap
    bool checkLineOfSightWithTileMap(sf::Vector2f start, sf::Vector2f end, std::unique_ptr<BoardTileMap>& tileMap) {
        
        float deltaX = end.x - start.x;
        float deltaY = end.y - start.y;
        float distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);
        
        if (distance < 1.0f) return true; // Very close, assume visible
        
        // Normalize direction
        float dirX = deltaX / distance;
        float dirY = deltaY / distance;
        
        // Step along the line checking for walls and barriers
        const float stepSize = 2.0f; // Smaller steps for more accuracy
        float currentDistance = 0.0f;
        
        while (currentDistance < distance) {
            float checkX = start.x + dirX * currentDistance;
            float checkY = start.y + dirY * currentDistance;
            
            // Get tile index from world position (positions off the board block nothing)
            if (auto tileIndex = tileMap->findTileIndex(sf::Vector2f(checkX, checkY))) {
                auto& tile = tileMap->getTile(*tileIndex);
                
                // Check if tile exists and is not walkable (wall or barrier like placed stick)
                if (tile && !tile->getWalkable()) return false; // Line of sight blocked by wall or barrier
            }
            currentDistance += stepSize;
        }
        return true; // Clear line of sight
    }

    bool boundingBoxCollision(const sf::Vector2f &position1, const sf::Vector2f &size1,
                                const sf::Vector2f &position2, const sf::Vector2f &size2) {

        float xOverlapStart = std::max(position1.x, position2.x);
        float yOverlapStart = std::max(position1.y, position2.y);
        float xOverlapEnd = std::min(position1.x + size1.x, position2.x + size2.x);
        float yOverlapEnd = std::min(position1.y + size1.y, position2.y + size2.y);

        return !(xOverlapStart >= xOverlapEnd || yOverlapStart >= yOverlapEnd); 
    }
    
}