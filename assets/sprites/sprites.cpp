//
//  sprites.cpp
//  sfml game template
//
//

#include "sprites.hpp"

#include <stdexcept>


// sprite class constructor; takes in position, scale, texture 
Sprite::Sprite(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture)
    : position(position), scale(scale), texture(texture), spriteCreated(std::make_unique<sf::Sprite>()), visibleState(true) {
    try {
        if (auto tex = texture.lock()) {  
            sf::Vector2u textureSize = tex->getSize(); 
            if (!textureSize.x || !textureSize.y) {
                throw std::runtime_error("Loaded sprite has size 0");
            }

            spriteCreated->setTexture(*tex); 
            spriteCreated->setPosition(position);
            spriteCreated->setScale(scale);

            log_info("Sprite initialized successfully");

        } else {
            throw std::runtime_error("Texture is no longer available");
        }
    }
    catch (const std::exception& e) {
        log_error(e.what());
        visibleState = false;
    }
}

// sets cut-out rect for sprite animation 
void Animated::setRects(int animNum){
    try {
        if (animNum < 0 || animNum > indexMax) {
            throw std::out_of_range("Animation index out of range.");
        }
        spriteCreated->setTextureRect(animationRects[animNum]);    
    }
    catch (const std::exception& e) {
        log_error("Error in setting texture: " + std::string(e.what()) + " | Index Max: " + std::to_string(indexMax) + " | Current Index: " + std::to_string(animNum));
    }
}

void Animated::changeAnimation(float deltaTime) {
    try {
        if (animChangeState) {
            elapsedTime += deltaTime;
            if (elapsedTime > Constants::ANIMATION_CHANGE_TIME) {
                ++currentIndex;
                if (currentIndex >= indexMax) {
                    currentIndex = 0;
                }
                setRects(currentIndex);
                elapsedTime = 0.0f;
            }
        }
    }
    catch (const std::exception& e) {
        log_error("Error in changing animation: " + std::string(e.what()) + " | Current Index: " + std::to_string(currentIndex));
    }
}

sf::IntRect Animated::getRects() const {
    try {
        if (animationRects.empty()) {
            throw std::runtime_error("Animation rects are empty.");
        }
        // log_info("Returning animation rect for index " + std::to_string(currentIndex % animationRects.size()));
        return animationRects[currentIndex % animationRects.size()];
    } 
    catch (const std::exception& e) {
        log_error("Error in getRects: " + std::string(e.what()));
        throw;
    }
}
