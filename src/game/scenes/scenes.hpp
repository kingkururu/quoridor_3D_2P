#pragma once

#include <array>
#include <memory>
#include <vector>
#include <SFML/Graphics.hpp>

#include "sound.hpp"
#include "fonts.hpp"

#include "physics.hpp"
#include "rules.hpp"
#include "utils.hpp"
#include "window.hpp"

// Base scene class
class Scene {
public:
  Scene(sf::RenderWindow& gameWindow, GameContext& context)
    : window(gameWindow), ctx(context), quadtree(0.0f, 0.0f, Constants::WORLD_WIDTH, Constants::WORLD_HEIGHT) {}
  virtual ~Scene() = default;

  // base functions inside scene
  void runScene();
  virtual void createAssets(){};

protected:
  sf::RenderWindow& window; // from game.hpp
  GameContext& ctx; // shared game state, owned by GameManager
  FlagSystem::SceneEvents sceneEvents; // scene's own flag events

  virtual void setInitialTimes(){};
  virtual void insertItemsInQuadtree(){};

  virtual void setTime(){};

  virtual void handleInput(){};

  virtual void respawnAssets(){};

  virtual void handleGameEvents(){};

  virtual void update(){};
  virtual void draw();
  virtual void moveViewPortWASD();

  void restartScene();

  template<typename drawableType>
  void drawVisibleObject(drawableType& drawable){ if (drawable && drawable->getVisibleState()) window.draw(*drawable); }

  physics::Quadtree quadtree;
};

// first screen: play on one computer, or go to the network lobby
class LobbyScene : public Scene {
public:
  LobbyScene(sf::RenderWindow& gameWindow, GameContext& context);
  void createAssets() override;

private:
  void handleGameEvents() override;
  void update() override;
  void draw() override;

  std::unique_ptr<Sprite> background;
  std::unique_ptr<Button> button; // 1 comp button
  std::unique_ptr<Button> button2; // 2 comp button

  std::unique_ptr<TextClass> titleText;
  std::unique_ptr<TextClass> hostCodeText;
};

// network lobby: host a game, or type the host's IP to join
class Lobby2Scene : public Scene {
public:
  Lobby2Scene(sf::RenderWindow& gameWindow, GameContext& context);
  void createAssets() override;

private:
  void handleInput() override;
  void handleGameEvents() override;
  void update() override;
  void draw() override;

  std::unique_ptr<Sprite> background;
  std::unique_ptr<Button> hostButton;

  std::unique_ptr<TextClass> hostIPText;
  std::unique_ptr<TextClass> joinCodeText;
};

// the main scene: board in the middle, each player's 3D view on the sides
class GamePlayScene : public Scene {
public:
  GamePlayScene(sf::RenderWindow& gameWindow, GameContext& context);
  void createAssets() override;

private:
  void insertItemsInQuadtree() override;

  void handleInput() override;
  void handleMouseKey();
  void handleMovementKeys();
  void handleEachPlayer(std::unique_ptr<Player>& playerNum, std::unique_ptr<Player>& playerToCheck, size_t& moveCount, unsigned int& prevPathIndex);

  // movement helpers for handleEachPlayer
  bool canWalkAtPosition(const Player& player, sf::Vector2f pos, sf::Vector2f currentPos, bool isBackward) const;
  int countWallCollisions(const sf::FloatRect& bounds) const;
  int getMaxTilesInDirection(unsigned int fromTileIndex, rules::Direction direction, bool isSpecialMove) const;
  rules::Direction getMovementDirection(const Player& player, bool forward) const;
  bool isOtherPlayerAt2Tiles(const Player* otherPlayer, unsigned int currentTileIndex, rules::Direction direction) const;
  void continueMovement(std::unique_ptr<Player>& player);
  bool attemptMovement(Player& player, const Player* otherPlayer, unsigned int currentTileIndex, bool isOnStartTile, bool isForward);
  void endTurnIfMoveDone(Player& player, size_t& moveCount, unsigned int& prevPathIndex, bool isOnStartTile);

  void setTime() override;

  void handleGameEvents() override;

  void update() override;

  void draw() override;
  void drawInLeftView();
  void drawInMiddleView();
  void drawInRightView();

  std::unique_ptr<Player> player; // blue
  std::unique_ptr<Player> player2; // red

  std::unique_ptr<Sprite> pawn; // for 3D rendering purposes; pawn is not player and is a blue sprite
  std::unique_ptr<Sprite> pawn2; // for 3D rendering purposes; pawn is not player and is a red sprite
  std::unique_ptr<Sprite> backgroundBig;
  std::unique_ptr<Sprite> backgroundBigFinal;
  std::unique_ptr<Sprite> backgroundBigHalfRed; // for 3D rendering
  std::unique_ptr<Sprite> backgroundBigHalfBlue; // for 3D rendering

  std::array<std::unique_ptr<Sprite>, Constants::STICKS_NUMBER / 2> sticksBlue;
  std::array<std::unique_ptr<Sprite>, Constants::STICKS_NUMBER / 2> sticksRed;

  std::array<std::shared_ptr<Tile>, 11> boardTiles; // indexed by rules::TileKind
  std::unique_ptr<BoardTileMap> boardTileMap; // for the board with walls and goals

  // for 3d walls
  sf::VertexArray rays; // player 1
  sf::VertexArray wallLine; // player 1
  sf::VertexArray rays2; // player 2
  sf::VertexArray wallLine2; // player 2

  std::unique_ptr<MusicClass> backgroundMusic;
  std::unique_ptr<SoundClass> buttonClickSound;

  std::unique_ptr<TextClass> introText;
  std::unique_ptr<TextClass> scoreText;
  std::unique_ptr<TextClass> endingText;
  std::unique_ptr<TextClass> player1Text; // for player 1
  std::unique_ptr<TextClass> player2Text; // for player 2

  unsigned int stickIndexBlue{};
  unsigned int stickIndexRed{};

  size_t p1pathCount{};
  unsigned int p1PrevPathIndex{};
  size_t p2pathCount{};
  unsigned int p2PrevPathIndex{};

  bool pawnRedBlocked = false; // for player 2
  bool pawnBlueBlocked = false; // for player 1
};
