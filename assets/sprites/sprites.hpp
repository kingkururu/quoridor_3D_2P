//
//  sprites.hpp
//  sfml game template
//
//

#pragma once

#include <memory>
#include <stdexcept>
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

    // base template for retrieving radius (based on sprite size)
    virtual float getRadius() const;
    // true for sprites that move by themselves (used by the quadtree to know what to re-sort)
    virtual bool isMovable() const { return false; }
    // true if the sprite's origin is its center rather than its top-left corner
    virtual bool isCentered() const { return false; }

    // draws sprite using window.draw(*sprite)
    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override { if (visibleState && spriteCreated) target.draw(*spriteCreated, states); }
    virtual void updateVisibility();

protected:
    sf::Vector2f position {};
    sf::Vector2f scale {};
    std::weak_ptr<sf::Texture> texture;
    std::unique_ptr<sf::Sprite> spriteCreated;
    bool visibleState {};
    float radius{};
    sf::Vector2f screenPosition {};
};

// movement state for sprites that move; mixed into NonStatic and Player
class Movable {
public:
    Movable(float speed, sf::Vector2f acceleration) : speed(speed), acceleration(acceleration) {}

    bool getMoveState() const { return moveState; }
    void setMoveState(bool newState) { moveState = newState; }
    float getSpeed() const { return speed; }
    void setSpeed(float newSpeed) { speed = newSpeed; }
    sf::Vector2f getAcceleration() const { return acceleration; }
    void setAcceleration(sf::Vector2f newAcc) { acceleration = newAcc; }
    sf::Vector2f getDirectionVector() const { return directionVector; }
    void setDirectionVector(sf::Vector2f dir) { directionVector = dir; }

protected:
    bool moveState = true;
    sf::Vector2f directionVector{};
    float speed {};
    sf::Vector2f acceleration{};
};

class Animated : public Sprite {
public:
    explicit Animated(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture, const std::vector<sf::IntRect> animationRects, unsigned const int indexMax, const std::vector<std::weak_ptr<sf::Uint8[]>>& bitMask)
        : Sprite(position, scale, texture), animationRects(animationRects), indexMax(indexMax), bitMask(bitMask) {}

    std::vector<sf::IntRect> const getAnimationRects() const { return animationRects; }
    void setAnimation(std::vector<sf::IntRect> AnimationRects) { animationRects = AnimationRects; }

    void setAnimChangeState(bool newState) { animChangeState = newState; }
    virtual void changeAnimation(float deltaTime);
    void setRects(int animNum);

    float getRadius() const override;
    sf::IntRect getRects() const;
    int getCurrIndex() const { return currentIndex; }
    std::shared_ptr<sf::Uint8[]> getBitmask(size_t index) const;

protected:
    std::vector<sf::IntRect> animationRects{};
    int currentIndex {};
    int indexMax {};
    float elapsedTime {};
    bool animChangeState = true;
    std::vector<std::weak_ptr<sf::Uint8[]>> bitMask{};
};

class NonAnimated : public Sprite { // add something inside later if necessary
public:
    using Sprite::Sprite;
};

// background class deriving from sprites; the background doesn't "actually move with physics", but moves constantly in a direction
class Background : public Sprite {
public:
    explicit Background(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture);

    // make background (can put any direction if only using primaryDirection, but need to put up/down in primary and right/left in secondary if using both)
    void updateBackground(float speed, const sf::FloatRect& viewBounds, float deltaTime,
                          SpriteComponents::Direction primaryDirection, SpriteComponents::Direction secondaryDirection = SpriteComponents::Direction::NONE);

    sf::Sprite& returnSpritesShape2() { return *spriteCreated2; }
    sf::Sprite& returnSpritesShape3() { return *spriteCreated3; }
    sf::Sprite& returnSpritesShape4() { return *spriteCreated4; }

    sf::FloatRect getViewBounds(sf::Sprite& spriteNum) const;

    bool getBackgroundMoveState() const { return backgroundMoveState; }
    void setBackgroundMoveState(bool newState) { backgroundMoveState = newState; }
    void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

private:
    // for right and left
    std::unique_ptr<sf::Sprite> spriteCreated2;
    // for up and down
    std::unique_ptr<sf::Sprite> spriteCreated3;
    // for left-over blank space
    std::unique_ptr<sf::Sprite> spriteCreated4;

    bool backgroundMoveState = true;
};

// static class deriving from sprites; refers to non-moving sprites
class Static : public Sprite {
public:
    using Sprite::Sprite;
};

// NonStatic class deriving from sprites; refers to moving sprites
class NonStatic : public Sprite, public Movable {
public:
    explicit NonStatic(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture, float speed, sf::Vector2f acceleration)
        : Sprite(position, scale, texture), Movable(speed, acceleration) {}

    bool isMovable() const override { return getMoveState(); }
};

// player class: an animated sprite that moves; refers to movable player
class Player : public Animated, public Movable {
 public:
    explicit Player(sf::Vector2f position, sf::Vector2f scale, std::weak_ptr<sf::Texture> texture,
                    float speed, sf::Vector2f acceleration,
                    const std::vector<sf::IntRect> animationRects, unsigned int indexMax,
                    const std::vector<std::weak_ptr<sf::Uint8[]>>& bitMask)
        : Animated(position, scale, texture, animationRects, indexMax, bitMask), Movable(speed, acceleration) {
        setHeadingAngle(spriteCreated->getRotation());
        sf::Vector2f playerCenter = sf::Vector2f( getRects().width / 2, getRects().height / 2);
        spriteCreated->setOrigin(playerCenter);  // Adjust the origin for the player sprite
    }

    void updatePlayer(sf::Vector2f newPos);
    void changeAnimation(float deltaTime) override;
    void setTurningLeft(bool turningLeft) { this->turningLeft = turningLeft; } // picks the animation row
    bool getJumpingState() const { return isJumping; }
    bool getFallingState() const { return isFalling; }
    void setJumpingState(bool jumpState) { isJumping = jumpState; }
    void setFallingState(bool fallState) { isFalling = fallState; }
    void setHeadingAngle(float headingAngle);
    float getHeadingAngle() const { return headingAngle; }
    bool isCentered() const override { return true; }
    bool isMovable() const override { return getMoveState(); }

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
    bool turningLeft = false;
    bool isJumping = false;
    bool isFalling = false;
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
                    const std::vector<sf::IntRect> animationRects, unsigned int indexMax,
                    const std::vector<std::weak_ptr<sf::Uint8[]>>& bitMask)
        : Animated(position, scale, texture, animationRects, indexMax, bitMask) {}

    void setClickedBool(bool click) { clicked = click; }
    bool getClickedBool() const { return clicked; }
    void setPosition(sf::Vector2f newPos) { position = newPos; spriteCreated->setPosition(position); }

private:
    bool clicked {};
};
