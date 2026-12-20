//
//  sprites.hpp
//  sfml game template
//
//

#pragma once

#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

#include "globals.hpp"


// base class for all sprites; contains position, scale, and texture
class Sprite : public sf::Drawable {
public:
    explicit Sprite(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture);
    virtual ~Sprite() = default;

    sf::Vector2f getSpritePos() const { return position; };
    void updateSpritePos(sf::Vector2f position) { this->position = position; spriteCreated->setPosition(position); }
    void changePosition(sf::Vector2f newPos) { position = newPos; } // call updatePos() to apply it to the drawn sprite
    void updatePos() { spriteCreated->setPosition(position); }
    sf::Sprite& returnSpritesShape() const { return *spriteCreated; }
    bool getVisibleState() const { return visibleState; }
    void setVisibleState(bool visibleState){ this->visibleState = visibleState; }
    sf::Vector2f getScreenPosition() const { return screenPosition; }
    void setScreenPosition(sf::Vector2f screenPosition){ this->screenPosition = screenPosition; }

    // true if the sprite's origin is its center rather than its top-left corner
    virtual bool isCentered() const { return false; }

    // draws sprite using window.draw(*sprite)
    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override { if (visibleState && spriteCreated) target.draw(*spriteCreated, states); }

protected:
    sf::Vector2f position {};
    sf::Vector2f scale {};
    std::weak_ptr<sf::Texture> texture;
    std::unique_ptr<sf::Sprite> spriteCreated;
    bool visibleState {};
    sf::Vector2f screenPosition {};
};

// movement state for sprites that move; mixed into Player
class Movable {
public:
    Movable(float speed, sf::Vector2f acceleration) : speed(speed), acceleration(acceleration) {}

    bool getMoveState() const { return moveState; }
    void setMoveState(bool newState) { moveState = newState; }
    float getSpeed() const { return speed; }
    sf::Vector2f getAcceleration() const { return acceleration; }

protected:
    bool moveState = true;
    float speed {};
    sf::Vector2f acceleration{};
};

class Animated : public Sprite {
public:
    explicit Animated(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture, const std::vector<sf::IntRect> animationRects, unsigned const int indexMax)
        : Sprite(position, scale, texture), animationRects(animationRects), indexMax(indexMax) {}

    void changeAnimation(float deltaTime);
    void setRects(int animNum);

    sf::IntRect getRects() const;

protected:
    std::vector<sf::IntRect> animationRects{};
    int currentIndex {};
    int indexMax {};
    float elapsedTime {};
    bool animChangeState = true;
};

// player class: an animated sprite that moves; refers to movable player
class Player : public Animated, public Movable {
 public:
    explicit Player(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture,
                    float speed, sf::Vector2f acceleration,
                    const std::vector<sf::IntRect> animationRects, unsigned int indexMax)
        : Animated(position, scale, texture, animationRects, indexMax), Movable(speed, acceleration) {
        setHeadingAngle(spriteCreated->getRotation());
        sf::Vector2f playerCenter = sf::Vector2f( getRects().width / 2, getRects().height / 2);
        spriteCreated->setOrigin(playerCenter);  // Adjust the origin for the player sprite
    }

    void setHeadingAngle(float headingAngle) { this->headingAngle = headingAngle; }
    float getHeadingAngle() const { return headingAngle; }
    bool isCentered() const override { return true; }

    bool getTurnInProgress() const { return turnInProgress; }
    int getTilesMovedThisTurn() const { return tilesMovedThisTurn; }
    bool getIsMoving() const { return isMoving; }
    int getCurrentDirection() const { return currentDirection; }
    sf::Vector2f getTargetPosition() const { return targetPosition; }

    void setTurnInProgress(bool turnInProgress) { this->turnInProgress = turnInProgress; }
    void setTilesMovedThisTurn(int tilesMovedThisTurn) { this->tilesMovedThisTurn = tilesMovedThisTurn; }
    void setIsMoving(bool isMoving) { this->isMoving = isMoving; }
    void setCurrentDirection(int currentDirection) { this->currentDirection = currentDirection; }
    void setTargetPosition(sf::Vector2f targetPosition) { this->targetPosition = targetPosition; spriteCreated->setPosition(targetPosition); }

    void setIsSpecialMovement(bool isSpecialMovement) { this->isSpecialMovement = isSpecialMovement; }
    bool getIsSpecialMovement() const { return isSpecialMovement; }
    void setHasReachedOtherPlayer(bool hasReachedOtherPlayer) { this->hasReachedOtherPlayer = hasReachedOtherPlayer; }
    bool getHasReachedOtherPlayer() const { return hasReachedOtherPlayer; }

    // resets the per-turn movement state
    void resetTurnState() {
        turnInProgress = false;
        tilesMovedThisTurn = 0;
        isMoving = false;
        isSpecialMovement = false;
        hasReachedOtherPlayer = false;
    }

 private:
    float headingAngle{};

    bool turnInProgress = false;
    int tilesMovedThisTurn = 0;
    bool isMoving = false;
    int currentDirection = -1; // a rules::Direction, or -1 when not moving
    sf::Vector2f targetPosition {};
    bool isSpecialMovement = false; // true if player is jumping over the other player (up to 4 tiles)
    bool hasReachedOtherPlayer = false; // true once the jump has reached the other player
};

class Button : public Animated {
public:
    explicit Button(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture,
                    const std::vector<sf::IntRect> animationRects, unsigned int indexMax)
        : Animated(position, scale, texture, animationRects, indexMax) {}
};
