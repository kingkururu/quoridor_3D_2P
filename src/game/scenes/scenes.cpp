#include "scenes.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////
// Base scene functions
//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////

void Scene::runScene() {
    if (ctx.flagEvents.gameEnd) return; // Early exit if game ended

    setTime();

    handleInput();

    respawnAssets();

    handleGameEvents();

    update();
    draw();
}

void Scene::draw(){
    window.clear(sf::Color::Black);
    window.display();
 }

void Scene::moveViewPortWASD(){
    // move view port
    if(ctx.flagEvents.aPressed) ctx.middleView.move(sf::Vector2f(-10, 0));
    if(ctx.flagEvents.dPressed) ctx.middleView.move(sf::Vector2f(10, 0));
    if(ctx.flagEvents.sPressed) ctx.middleView.move(sf::Vector2f(0, 10));
    if(ctx.flagEvents.wPressed) ctx.middleView.move(sf::Vector2f(0, -10));
}

// Resets everything for scene to start again. The position, moveState, flagEvents, etc are all reset
void Scene::restartScene() {
    sceneEvents.resetFlags();
}

//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////
// Lobby Scene down below
//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////

LobbyScene::LobbyScene(sf::RenderWindow& gameWindow, GameContext& context) : Scene(gameWindow, context) { log_info("lobby scene made"); }

void LobbyScene::createAssets(){
    background = std::make_unique<Sprite>(Constants::BACKGROUNDBIG_POSITION, Constants::BACKGROUNDBIG_SCALE, Constants::BACKGROUND1_TEXTURE);
    titleText = std::make_unique<TextClass>(Constants::LOBBYTEXT_POSITION, Constants::LOBBYTEXT_SIZE, Constants::LOBBYTEXT_COLOR, Constants::LOBBYTEXT_FONT, Constants::LOBBYTEXT_MESSAGE);
    hostCodeText = std::make_unique<TextClass>(Constants::HOSTCODETEXT_POSITION, Constants::HOSTCODETEXT_SIZE, Constants::HOSTCODETEXT_COLOR, Constants::LOBBYTEXT_FONT, Constants::HOSTCODETEXT_MESSAGE);

    button = std::make_unique<Button>(Constants::BUTTON1_POSITION, Constants::BUTTON1_SCALE, Constants::BUTTON1_TEXTURE, Constants::BUTTON1_ANIMATIONRECTS, Constants::BUTTON1_INDEXMAX, utils::convertToWeakPtrVector(Constants::BUTTON1_BITMASK));
    button->setRects(0); // set to first rect

    button2 = std::make_unique<Button>(Constants::BUTTON2_POSITION, Constants::BUTTON1_SCALE, Constants::BUTTON2_TEXTURE, Constants::BUTTON1_ANIMATIONRECTS, Constants::BUTTON1_INDEXMAX, utils::convertToWeakPtrVector(Constants::BUTTON2_BITMASK));
    button2->setRects(0); // set to first rect

    log_info("created assets in lobby scene");
}

void LobbyScene::handleGameEvents() {
    if(physics::collisionHelper(button, ctx.worldMouseClickedPosition_f)) {
        ctx.lobbyEvents.sceneEnd = true;
        ctx.lobbyEvents.sceneStart = false;

        ctx.gameScene1Flags.sceneStart = true;

        ctx.flagEvents.mouseClicked = false;
    }
    if(physics::collisionHelper(button2, ctx.worldMouseClickedPosition_f)) {
        ctx.lobbyEvents.sceneEnd = true;
        ctx.lobbyEvents.sceneStart = false;

        ctx.lobby2Events.sceneStart = true;

        ctx.flagEvents.mouseClicked = false;
    }
}

void LobbyScene::update() {
    button->changeAnimation(ctx.deltaTime);
    button2->changeAnimation(ctx.deltaTime);
}

void LobbyScene::draw() {
    window.clear(sf::Color::White);

    drawVisibleObject(background);
    drawVisibleObject(titleText);

    drawVisibleObject(button);
    drawVisibleObject(button2);

    window.display();
}

//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////
// Lobby2 Scene down below
//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////

Lobby2Scene::Lobby2Scene(sf::RenderWindow& gameWindow, GameContext& context) : Scene(gameWindow, context) { log_info("lobby2 scene made"); }

void Lobby2Scene::createAssets(){
    background = std::make_unique<Sprite>(Constants::BACKGROUNDBIG_POSITION, Constants::BACKGROUNDBIG_SCALE, Constants::BACKGROUND2_TEXTURE);

    joinCodeText = std::make_unique<TextClass>(Constants::HOSTCODETEXT_POSITION, Constants::HOSTCODETEXT_SIZE, Constants::HOSTCODETEXT_COLOR, Constants::LOBBYTEXT_FONT, Constants::HOSTCODETEXT_MESSAGE);
    hostIPText = std::make_unique<TextClass>(Constants::HOSTIPTEXT_POSITION, Constants::HOSTIPTEXT_SIZE, Constants::HOSTIPTEXT_COLOR, Constants::LOBBYTEXT_FONT, "");

    hostButton = std::make_unique<Button>(Constants::BUTTON3_POSITION, Constants::BUTTON3_SCALE, Constants::BUTTON3_TEXTURE, Constants::BUTTON3_ANIMATIONRECTS, Constants::BUTTON3_INDEXMAX, utils::convertToWeakPtrVector(Constants::BUTTON3_BITMASK));
    hostButton->setRects(0); // set to first rect

    log_info("created assets in lobby2 scene");
}

void Lobby2Scene::handleInput() {
    if(joinCodeText) {
        // show the IP typed so far
        if(!ctx.inputText.empty()) joinCodeText->updateText("Host IP + Enter:\n" + ctx.inputText);
        else joinCodeText->updateText(Constants::HOSTCODETEXT_MESSAGE);
    }
}

void Lobby2Scene::handleGameEvents() {
    if(physics::collisionHelper(hostButton, ctx.worldMouseClickedPosition_f)) {
        ctx.lobby2Events.sceneEnd = true;
        ctx.lobby2Events.sceneStart = false;
        ctx.lobby2Events.hostButtonClicked = true;
        ctx.gameScene1Flags.sceneStart = true;

        ctx.flagEvents.mouseClicked = false;
    }
}

void Lobby2Scene::update() {
    if(hostIPText) hostIPText->updateText("Local IP:" + ctx.hostIP);
    if(hostButton) hostButton->changeAnimation(ctx.deltaTime);
}

void Lobby2Scene::draw() {
    window.clear(sf::Color::White);
    drawVisibleObject(background);

    drawVisibleObject(hostButton);
    drawVisibleObject(hostIPText);
    drawVisibleObject(joinCodeText);

    window.display();
}

//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////
// Game Scene #1 down below
//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////

GamePlayScene::GamePlayScene(sf::RenderWindow& gameWindow, GameContext& context) : Scene(gameWindow, context) {
    ctx.leftView.setSize(Constants::VIEW_SIZE_X, Constants::VIEW_SIZE_Y);
    ctx.leftView.setCenter(Constants::VIEW_SIZE_X / 2, Constants::VIEW_SIZE_Y / 2);
    ctx.leftView.setViewport(sf::FloatRect(0.0f, 0.0f, 0.333f, 1.0f));

    ctx.middleView.setSize(Constants::VIEW_SIZE_X, Constants::VIEW_SIZE_Y);
    ctx.middleView.setCenter(Constants::VIEW_SIZE_X / 2, Constants::VIEW_SIZE_Y / 2);
    ctx.middleView.setViewport(sf::FloatRect(0.333f, 0.0f, 0.333f, 1.0f));

    ctx.rightView.setSize(Constants::VIEW_SIZE_X, Constants::VIEW_SIZE_Y);
    ctx.rightView.setCenter(Constants::VIEW_SIZE_X / 2, Constants::VIEW_SIZE_Y / 2);
    ctx.rightView.setViewport(sf::FloatRect(0.667f, 0.0f, 0.333f, 1.0f));

    log_info("gameplay scene made");
}

// Gets called once before the main game loop
void GamePlayScene::createAssets() {
    try {
        globalTimer.Reset();

        player = std::make_unique<Player>(Constants::SPRITE1_POSITION, Constants::SPRITE1_SCALE, Constants::SPRITE1_TEXTURE, Constants::SPRITE1_SPEED, Constants::SPRITE1_ACCELERATION,
                                          Constants::SPRITE1_ANIMATIONRECTS, Constants::SPRITE1_INDEXMAX, utils::convertToWeakPtrVector(Constants::SPRITE1_BITMASK));
        player2 = std::make_unique<Player>(Constants::SPRITE2_POSITION, Constants::SPRITE2_SCALE, Constants::SPRITE2_TEXTURE, Constants::SPRITE2_SPEED, Constants::SPRITE2_ACCELERATION,
                                          Constants::SPRITE2_ANIMATIONRECTS, Constants::SPRITE2_INDEXMAX, utils::convertToWeakPtrVector(Constants::SPRITE2_BITMASK));
        player2->returnSpritesShape().rotate(180.0f);
        player2->setHeadingAngle(player2->returnSpritesShape().getRotation());

        for(int i = 0; i < Constants::STICKS_NUMBER / 2; ++i) sticksBlue[i] = std::make_unique<Sprite>(Constants::STICK_POSITIONSBLUE[i], Constants::STICK_SCALE, Constants::STICK_TEXTURE);
        for(int i = 0; i < Constants::STICKS_NUMBER / 2; ++i) sticksRed[i] = std::make_unique<Sprite>(Constants::STICK_POSITIONSRED[i], Constants::STICK_SCALE, Constants::STICK_TEXTURE);

        pawn = std::make_unique<Sprite>(Constants::PAWN1_POSITION, Constants::PAWN1_SCALE, Constants::PAWN1_TEXTURE);
        pawn2 = std::make_unique<Sprite>(Constants::PAWN2_POSITION, Constants::PAWN2_SCALE, Constants::PAWN2_TEXTURE);

        backgroundBig = std::make_unique<Sprite>(Constants::BACKGROUNDBIG_POSITION, Constants::BACKGROUNDBIG_SCALE, Constants::BACKGROUNDBIG_TEXTURE);

        backgroundBigFinal = std::make_unique<Sprite>(Constants::BACKGROUNDBIGFINAL_POSITION, Constants::BACKGROUNDBIGFINAL_SCALE, Constants::BACKGROUNDBIGFINAL_TEXTURE);
        backgroundBigFinal->setVisibleState(false); // hide final background at the start

        backgroundBigHalfRed = std::make_unique<Sprite>(Constants::BACKGROUNDBIGHALF_POSITION, Constants::BACKGROUNDBIGHALF_SCALE, Constants::BACKGROUNDBIGHALF_TEXTURE);
        backgroundBigHalfRed->setVisibleState(false); // hide half background at the start

        backgroundBigHalfBlue = std::make_unique<Sprite>(Constants::BACKGROUNDBIGHALF_POSITION, Constants::BACKGROUNDBIGHALF_SCALE, Constants::BACKGROUNDBIGHALF_TEXTURE);
        backgroundBigHalfBlue->setVisibleState(false); // hide half background at the start

        // one tile type per rules::TileKind; borders are not walkable, every other tile starts walkable
        const std::array<size_t, 11> tileRectIndex = {
            Constants::WALL_TILEX_INDEX, Constants::WALL_TILEY_INDEX, Constants::PATH_TILE_INDEX,
            Constants::P1_GOAL_TILE_INDEX, Constants::P2_GOAL_TILE_INDEX, Constants::BLANKWALL_TILE_INDEX,
            Constants::BLANKP1_INDEX, Constants::BLANKP2_INDEX,
            Constants::WALL_INDEX, Constants::WALLBLANK_INDEX, Constants::WALLTOP_INDEX
        };
        for (size_t kind = 0; kind < boardTiles.size(); ++kind) {
            bool walkable = kind < static_cast<size_t>(rules::TileKind::BorderLong);
            size_t rect = tileRectIndex[kind];
            boardTiles[kind] = std::make_shared<Tile>(Constants::BOARDTILES_SCALE, Constants::BOARDTILES_TEXTURE, Constants::BOARDTILES_RECTS[rect], Constants::BOARDTILES_BITMASK[rect], walkable);
        }

        boardTileMap = std::make_unique<BoardTileMap>(boardTiles, Constants::BOARDTILES_ROW, Constants::BOARDTILES_COL); // 19 x 21 tiles including walls

        rays = sf::VertexArray(sf::Quads, Constants::RAYS_NUM);
        rays2 = sf::VertexArray(sf::Quads, Constants::RAYS_NUM);

        // Music
        backgroundMusic = std::make_unique<MusicClass>(std::move(Constants::BACKGROUNDMUSIC_MUSIC), Constants::BACKGROUNDMUSIC_VOLUME);
        if(backgroundMusic) backgroundMusic->returnMusic().play();
        if(backgroundMusic) backgroundMusic->returnMusic().setLoop(Constants::BACKGROUNDMUSIC_LOOP);

        buttonClickSound = std::make_unique<SoundClass>(Constants::BUTTONCLICK_SOUNDBUFF, Constants::BUTTONCLICKSOUND_VOLUME);

        // Text
        introText = std::make_unique<TextClass>(Constants::TEXT_POSITION, Constants::TEXT_SIZE, Constants::TEXT_COLOR, Constants::TEXT_FONT, Constants::TEXT_MESSAGE);
        scoreText = std::make_unique<TextClass>(Constants::SCORETEXT_POSITION, Constants::SCORETEXT_SIZE, Constants::SCORETEXT_COLOR, Constants::TEXT_FONT, Constants::SCORETEXT_MESSAGE);
        endingText = std::make_unique<TextClass>(Constants::ENDINGTEXT_POSITION, Constants::ENDINGTEXT_SIZE, Constants::ENDINGTEXT_COLOR, Constants::TEXT_FONT, Constants::ENDINGTEXT_MESSAGE);
        endingText->setVisibleState(false); // hide ending text at the start

        player1Text = std::make_unique<TextClass>(Constants::PLAYER1TEXT_POSITION, Constants::PLAYER1TEXT_SIZE, Constants::PLAYER1TEXT_COLOR, Constants::TEXT_FONT, Constants::PLAYER1TEXT_MESSAGE);
        player2Text = std::make_unique<TextClass>(Constants::PLAYER2TEXT_POSITION, Constants::PLAYER2TEXT_SIZE, Constants::PLAYER2TEXT_COLOR, Constants::TEXT_FONT, Constants::PLAYER2TEXT_MESSAGE);
        insertItemsInQuadtree();
        setInitialTimes();

        globalTimer.End("initializing assets in scene 1"); // for logging purposes
    }
    catch (const std::exception& e) {
        log_error("Exception in createAssets: " + std::string(e.what()));
    }
}

// Only the players go in the quadtree: the board tiles never move and are looked up
// through the board's own grid (BoardTileMap::getTilesInRect).
void GamePlayScene::insertItemsInQuadtree(){
    quadtree.insert(player);
    quadtree.insert(player2);
}

void GamePlayScene::setTime(){
    if(ctx.gameScene1Flags.begin){
        ctx.globalTime += ctx.deltaTime;
    }
    if(ctx.flagEvents.spacePressed || ctx.spacePressedElapsedTime) {
        ctx.spacePressedElapsedTime += ctx.deltaTime;
    } else {
        ctx.spacePressedElapsedTime = 0.0f;
    }
}

void GamePlayScene::handleInput() {
    handleMouseKey();
    handleMovementKeys();
}

// Moves the current player's next stick to the wall slot under the mouse, and places it on click
// if Quoridor's rules allow a wall there.
void GamePlayScene::handleMouseKey() {
    bool blueTurn = ctx.gameScene1Flags.playerBlueTurn;
    bool redTurn = ctx.gameScene1Flags.playerRedTurn;
    if (!boardTileMap || !player || !player2 || (!blueTurn && !redTurn)) return;

    // the waiting player's next stick goes back to its pile, in case it was left previewed on the board
    auto& waitingSticks = blueTurn ? sticksRed : sticksBlue;
    const auto& waitingPile = blueTurn ? Constants::STICK_POSITIONSRED : Constants::STICK_POSITIONSBLUE;
    unsigned int waitingIndex = blueTurn ? stickIndexRed : stickIndexBlue;
    if (waitingIndex < waitingSticks.size() && waitingSticks[waitingIndex]) {
        sf::Sprite& stick = waitingSticks[waitingIndex]->returnSpritesShape();
        stick.setPosition(waitingPile[waitingIndex]);
        stick.setRotation(0.0f);
        stick.setColor(sf::Color::White);
    }

    unsigned int& stickIndex = blueTurn ? stickIndexBlue : stickIndexRed;
    if (stickIndex >= Constants::STICKS_NUMBER / 2) return; // no sticks left

    sf::Vector2f mousePos = ctx.middleViewMouseCurrentPosition_f;
    if (mousePos.x == 0.0f && mousePos.y == 0.0f) mousePos = sf::Vector2f{20.0f, 20.0f}; // Default position

    std::optional<size_t> currentTileIndex = boardTileMap->findTileIndex(mousePos);
    if (!currentTileIndex) return; // Mouse is outside the board

    // Find closest grey tile (wall slot) if current isn't grey
    size_t targetTileIndex = *currentTileIndex;
    if (!boardTileMap->isGreyTile(targetTileIndex)) {
        float minDistance = std::numeric_limits<float>::max();
        bool foundGreyTile = false;

        for (size_t i = 0; i < boardTileMap->getTileMapNumber(); ++i) {
            if (!boardTileMap->isGreyTile(i)) continue;
            sf::Vector2f tilePos = boardTileMap->getTile(i)->getTileSprite().getPosition();
            float distance = std::hypot(mousePos.x - tilePos.x, mousePos.y - tilePos.y);
            if (distance < minDistance) {
                minDistance = distance;
                targetTileIndex = i;
                foundGreyTile = true;
            }
        }
        if (!foundGreyTile) return;
    }

    bool isVertical = boardTileMap->isVerticalWallTile(targetTileIndex);
    sf::Vector2f stickPos = boardTileMap->getTile(targetTileIndex)->getTileSprite().getPosition();
    if (isVertical) stickPos.x += 9.0f;

    std::optional<size_t> bluePlayerTile = boardTileMap->findTileIndex(player->getSpritePos());
    std::optional<size_t> redPlayerTile = boardTileMap->findTileIndex(player2->getSpritePos());
    bool canPlace = bluePlayerTile && redPlayerTile &&
                    rules::canPlaceWall(boardTileMap->getWalkableGrid(), targetTileIndex, *bluePlayerTile, *redPlayerTile);

    // preview the stick where it would go; red tint if the rules don't allow it there
    sf::Sprite& stick = (blueTurn ? sticksBlue[stickIndex] : sticksRed[stickIndex])->returnSpritesShape();
    stick.setPosition(stickPos);
    stick.setRotation(isVertical ? 90.0f : 0.0f);
    stick.setColor(canPlace ? sf::Color::White : sf::Color(255, 80, 80, 160));

    if (!ctx.flagEvents.mouseClicked || !canPlace) return; // Only apply changes on a valid click

    for (size_t tile : rules::wallTilesFor(targetTileIndex).tiles) boardTileMap->getTile(tile)->setWalkable(false);

    ++stickIndex;
    ctx.gameScene1Flags.stickPlaced = true;
    if (buttonClickSound) buttonClickSound->returnSound().play();
}

void GamePlayScene::handleMovementKeys() {
    handleEachPlayer(player, player2, p1pathCount, p1PrevPathIndex);
    handleEachPlayer(player2, player, p2pathCount, p2PrevPathIndex);
}

// Counts the non-walkable tiles (walls, borders) overlapping bounds
int GamePlayScene::countWallCollisions(const sf::FloatRect& bounds) const {
    int collisionCount = 0;
    for (size_t index : boardTileMap->getTilesInRect(bounds)) {
        const auto& tile = boardTileMap->getTile(index);
        if (tile && tile->getVisibleState() && !tile->getWalkable() &&
            tile->getTileSprite().getGlobalBounds().intersects(bounds)) ++collisionCount;
    }
    return collisionCount;
}

// Whether the player can stand at pos. When backing up, the player may already touch a
// wall, so it is enough not to touch more walls than it does now.
bool GamePlayScene::canWalkAtPosition(const Player& player, sf::Vector2f pos, sf::Vector2f currentPos, bool isBackward) const {
    sf::FloatRect playerBounds = player.returnSpritesShape().getGlobalBounds();
    auto boundsAt = [&](sf::Vector2f p) {
        return sf::FloatRect(p.x - playerBounds.width * 0.3f, p.y - playerBounds.height * 0.2f,
                             playerBounds.width * 0.6f, playerBounds.height * 0.4f);
    };

    int collisionCount = countWallCollisions(boundsAt(pos));
    if (isBackward) return collisionCount <= countWallCollisions(boundsAt(currentPos));
    return collisionCount == 0;
}

// How many tiles (a square is 2 tiles away: gap, then square) the player may move from a tile
int GamePlayScene::getMaxTilesInDirection(unsigned int fromTileIndex, rules::Direction direction, bool isSpecialMove) const {
    using rules::Direction;
    const int lastCol = rules::BOARD_COLS - 1;
    int col = fromTileIndex % rules::BOARD_COLS;

    // the start columns sit right next to the first path column, without a gap
    if ((direction == Direction::Right && (boardTileMap->isP1StartTile(fromTileIndex) || (col + 1 < rules::BOARD_COLS && boardTileMap->isP2StartTile(fromTileIndex + 1)))) ||
        (direction == Direction::Left && ((col > 0 && boardTileMap->isP1StartTile(fromTileIndex - 1)) || boardTileMap->isP2StartTile(fromTileIndex)))) return 1;

    int baseTiles = 0;
    switch (direction) {
        case Direction::Up:
        case Direction::Down:  baseTiles = 2; break;
        case Direction::Right: baseTiles = (col >= lastCol) ? 0 : ((col == 0 || col == lastCol - 1) ? 1 : 2); break;
        case Direction::Left:  baseTiles = (col == 0) ? 0 : ((col == 1 || col == lastCol) ? 1 : 2); break;
    }
    return isSpecialMove ? (baseTiles * 2) : baseTiles;
}

// Board direction the player faces (or backs into), from its rotation
rules::Direction GamePlayScene::getMovementDirection(const Player& player, bool forward) const {
    float angle = std::fmod(player.returnSpritesShape().getRotation(), 360.0f);
    if (angle < 0) angle += 360.0f;

    rules::Direction direction = (angle >= 315 || angle < 45) ? rules::Direction::Right :
                                 (angle < 135)                ? rules::Direction::Down :
                                 (angle < 225)                ? rules::Direction::Left : rules::Direction::Up;
    return forward ? direction : rules::opposite(direction);
}

bool GamePlayScene::isOtherPlayerAt2Tiles(const Player* otherPlayer, unsigned int currentTileIndex, rules::Direction direction) const {
    if (!otherPlayer) return false;
    std::optional<size_t> otherPlayerTileIndex = boardTileMap->findTileIndex(otherPlayer->getSpritePos());
    int expectedTileIndex = rules::adjacentIndex(currentTileIndex, direction, 2);
    return otherPlayerTileIndex && expectedTileIndex != -1 && static_cast<size_t>(expectedTileIndex) == *otherPlayerTileIndex;
}

// Moves the player toward its target tile; snaps onto it once close enough
void GamePlayScene::continueMovement(std::unique_ptr<Player>& playerNum) {
    sf::Vector2f targetPosition = playerNum->getTargetPosition();
    sf::Vector2f playerPos = playerNum->getSpritePos();
    float distance = std::hypot(targetPosition.x - playerPos.x, targetPosition.y - playerPos.y);

    if (distance <= Constants::TILE_THRESHOLD) {
        playerNum->changePosition(targetPosition);
        playerNum->updatePos();
        playerNum->setIsMoving(false);
        playerNum->setCurrentDirection(-1);

        if (playerNum->getIsSpecialMovement() && !playerNum->getHasReachedOtherPlayer()) playerNum->setHasReachedOtherPlayer(true);
        return;
    }

    switch (static_cast<rules::Direction>(playerNum->getCurrentDirection())) {
        case rules::Direction::Up:    physics::spriteMover(playerNum, physics::moveUp, ctx.deltaTime); break;
        case rules::Direction::Right: physics::spriteMover(playerNum, physics::moveRight, ctx.deltaTime); break;
        case rules::Direction::Down:  physics::spriteMover(playerNum, physics::moveDown, ctx.deltaTime); break;
        case rules::Direction::Left:  physics::spriteMover(playerNum, physics::moveLeft, ctx.deltaTime); break;
    }
}

// Starts a move forward (W) or backward (S). Returns true if the player started moving.
// Off the start column a player moves one square per turn, or jumps over the other
// player (two moves of one square) when they stand face to face.
bool GamePlayScene::attemptMovement(Player& playerNum, const Player* otherPlayer, unsigned int currentTileIndex, bool isOnStartTile, bool isForward) {
    int tilesMovedThisTurn = playerNum.getTilesMovedThisTurn();
    bool isSpecialMovement = playerNum.getIsSpecialMovement();
    bool hasReachedOtherPlayer = playerNum.getHasReachedOtherPlayer();

    // free movement on the start column, otherwise the normal restrictions apply
    if (!isOnStartTile) {
        if (!isSpecialMovement && tilesMovedThisTurn > 0) return false;
        if (isSpecialMovement && tilesMovedThisTurn >= 4) return false;
    }

    rules::Direction direction = getMovementDirection(playerNum, isForward);

    if (!isOnStartTile && !isSpecialMovement && tilesMovedThisTurn == 0 && isOtherPlayerAt2Tiles(otherPlayer, currentTileIndex, direction)) {
        playerNum.setIsSpecialMovement(true);
        isSpecialMovement = true;
    }
    else if (!isOnStartTile && isSpecialMovement && !hasReachedOtherPlayer) return false;

    int maxTiles = getMaxTilesInDirection(currentTileIndex, direction, isSpecialMovement);
    if (maxTiles <= 0) return false;
    int movementDistance = std::min(2, maxTiles);

    // Find furthest valid position
    sf::Vector2f currentPos = playerNum.getSpritePos();
    int validDistance = 0;
    for (int dist = 1; dist <= movementDistance; ++dist) {
        int testTileIndex = rules::adjacentIndex(currentTileIndex, direction, dist);
        if (testTileIndex == -1) break;

        if (canWalkAtPosition(playerNum, boardTileMap->getTileCenter(testTileIndex), currentPos, !isForward)) validDistance = dist;
        else break;
    }

    if (validDistance > 0) {
        playerNum.setTurnInProgress(true);

        int finalTileIndex = rules::adjacentIndex(currentTileIndex, direction, validDistance);
        playerNum.setTargetPosition(boardTileMap->getTileCenter(finalTileIndex));
        playerNum.setCurrentDirection(static_cast<int>(direction));
        playerNum.setIsMoving(true);

        if (!isOnStartTile) playerNum.setTilesMovedThisTurn(tilesMovedThisTurn + validDistance);
        return true;
    }

    // couldn't move and haven't moved yet: the turn hasn't started
    if (!isOnStartTile && tilesMovedThisTurn == 0) {
        playerNum.setTurnInProgress(false);
        playerNum.setIsSpecialMovement(false);
        playerNum.setHasReachedOtherPlayer(false);
    }
    return false;
}

// The turn ends once the player stopped on a new square (and finished a jump, if jumping).
// Moving along the start column never ends the turn.
void GamePlayScene::endTurnIfMoveDone(Player& playerNum, size_t& moveCount, unsigned int& prevPathIndex, bool isOnStartTile) {
    std::optional<size_t> newTileIndex = boardTileMap->findTileIndex(playerNum.getSpritePos());
    if (!newTileIndex) return;

    bool isSpecialMovement = playerNum.getIsSpecialMovement();
    bool shouldEndTurn = !isSpecialMovement || (playerNum.getHasReachedOtherPlayer() && playerNum.getTilesMovedThisTurn() >= 4);

    if (*newTileIndex != prevPathIndex && !playerNum.getIsMoving() && shouldEndTurn && !isOnStartTile) {
        ctx.gameScene1Flags.moved = true;
        moveCount = 0;
        playerNum.resetTurnState();
        prevPathIndex = static_cast<unsigned int>(*newTileIndex);
    }
}

void GamePlayScene::handleEachPlayer(std::unique_ptr<Player>& playerNum, std::unique_ptr<Player>& playerToCheck, size_t& moveCount, unsigned int& prevPathIndex) {
    if (!playerNum || !playerNum->getMoveState() || !boardTileMap) return;

    std::optional<size_t> currentTileIndex = boardTileMap->findTileIndex(playerNum->getSpritePos());
    if (!currentTileIndex) return;

    // Reset turn state at beginning of new move cycle
    if (moveCount == 0) {
        prevPathIndex = static_cast<unsigned int>(*currentTileIndex);
        playerNum->resetTurnState();
    }
    ++moveCount;

    bool isOnStartTile = boardTileMap->isP1StartTile(*currentTileIndex) || boardTileMap->isP2StartTile(*currentTileIndex);

    // Handle ongoing movement
    if (playerNum->getIsMoving()) {
        continueMovement(playerNum);
        return;
    }

    // Handle rotation input - free rotation on start tiles and before moving
    bool canRotate = isOnStartTile || !playerNum->getTurnInProgress() || playerNum->getTilesMovedThisTurn() == 0 ||
                     (playerNum->getIsSpecialMovement() && playerNum->getHasReachedOtherPlayer());
    if ((ctx.flagEvents.aPressed || ctx.flagEvents.dPressed) && canRotate) {
        if (ctx.flagEvents.aPressed) playerNum->returnSpritesShape().rotate(-3.0f);
        if (ctx.flagEvents.dPressed) playerNum->returnSpritesShape().rotate(3.0f);
        playerNum->setHeadingAngle(playerNum->returnSpritesShape().getRotation());
    }

    // Trigger movement
    if (ctx.flagEvents.wPressed) attemptMovement(*playerNum, playerToCheck.get(), *currentTileIndex, isOnStartTile, true);
    if (ctx.flagEvents.sPressed) attemptMovement(*playerNum, playerToCheck.get(), *currentTileIndex, isOnStartTile, false);

    // Apply screen boundaries
    sf::Vector2f finalPos = playerNum->getSpritePos();
    sf::FloatRect bounds = playerNum->returnSpritesShape().getGlobalBounds();
    playerNum->changePosition(sf::Vector2f{
        std::clamp(finalPos.x, bounds.width / 2, Constants::VIEW_SIZE_X - bounds.width / 2),
        std::clamp(finalPos.y, bounds.height / 2, Constants::VIEW_SIZE_Y - bounds.height / 2)
    });
    playerNum->updatePos();

    endTurnIfMoveDone(*playerNum, moveCount, prevPathIndex, isOnStartTile);
}

void GamePlayScene::handleGameEvents() {
    player1Text->updateText(Constants::PLAYER1TEXT_MESSAGE + " " + std::to_string(Constants::STICKS_NUMBER / 2 - stickIndexBlue) + "/" + std::to_string(Constants::STICKS_NUMBER / 2));
    player2Text->updateText(Constants::PLAYER2TEXT_MESSAGE + " " + std::to_string(Constants::STICKS_NUMBER / 2 - stickIndexRed) + "/" + std::to_string(Constants::STICKS_NUMBER / 2));

    sf::Vector2f sideViewSize = ctx.leftView.getSize(); // left and right views have the same size
    physics::calculateRayCast3d(player, boardTileMap, rays, wallLine, sideViewSize); // board specific
    physics::calculateRayCast3d(player2, boardTileMap, rays2, wallLine2, sideViewSize); // board specific

    pawn2->updateSpritePos(player2->getSpritePos());
    pawn->updateSpritePos(player->getSpritePos());

    physics::calculateSprite3D(pawn2, player, boardTileMap, pawnRedBlocked, sideViewSize);
    physics::calculateSprite3D(pawn, player2, boardTileMap, pawnBlueBlocked, sideViewSize);

    backgroundBigHalfRed->setVisibleState(pawnRedBlocked);
    backgroundBigHalfBlue->setVisibleState(pawnBlueBlocked);

    auto showWinner = [&](const std::string& message) {
        ctx.flagEvents.gameEnd = true;
        backgroundBigFinal->setVisibleState(true); // show final background
        backgroundBig->setVisibleState(false); // hide initial background
        introText->updateText(message);
        endingText->setVisibleState(true);
    };

    // check which player's turn it is
    if(ctx.gameScene1Flags.playerBlueTurn) {
        introText->updateText("waiting for BLUE turn . . .");
        player->setMoveState(true); // blue can move
        player2->setMoveState(false); // red cannot move

        if(ctx.gameScene1Flags.moved || ctx.gameScene1Flags.stickPlaced) {
            ctx.gameScene1Flags.playerBlueTurn = false; // switch to red's turn
            ctx.gameScene1Flags.playerRedTurn = true;
            ctx.gameScene1Flags.moved = false;
            ctx.gameScene1Flags.stickPlaced = false;
        }

        if(boardTileMap->isP2StartTile(boardTileMap->getTileIndex(player->getSpritePos()))) showWinner("Player blue wins!");
    }
    else if(ctx.gameScene1Flags.playerRedTurn) {
        introText->updateText("waiting for RED turn . . .");
        player2->setMoveState(true); // red can move
        player->setMoveState(false); // blue cannot move

        if(ctx.gameScene1Flags.moved || ctx.gameScene1Flags.stickPlaced) {
            ctx.gameScene1Flags.playerRedTurn = false; // switch to blue's turn
            ctx.gameScene1Flags.playerBlueTurn = true;
            ctx.gameScene1Flags.moved = false;
            ctx.gameScene1Flags.stickPlaced = false;
        }

        if(boardTileMap->isP1StartTile(boardTileMap->getTileIndex(player2->getSpritePos()))) showWinner("Player red wins!");
    }
}

void GamePlayScene::update() {
    try {
        quadtree.update();
    }
    catch (const std::exception& e) {
        log_error("Exception in updateSprites: " + std::string(e.what()));
    }
}

// Draws only the visible sprite and texts
void GamePlayScene::draw() {
    try {
        window.clear(sf::Color::Black); // set the base background color black

        drawInLeftView();
        drawInMiddleView();
        drawInRightView();

        window.display();
    }
    catch (const std::exception& e) {
        log_error("Exception in draw: " + std::string(e.what()));
    }
}

void GamePlayScene::drawInLeftView(){
    window.setView(ctx.leftView);

    drawVisibleObject(backgroundBig);
    drawVisibleObject(backgroundBigFinal);

    drawVisibleObject(scoreText);

    if(pawnRedBlocked){
        drawVisibleObject(pawn2);
        drawVisibleObject(backgroundBigHalfRed);
        window.draw(wallLine);
    } else {
        window.draw(wallLine);
        drawVisibleObject(pawn2);
    }
    drawVisibleObject(endingText);
}

void GamePlayScene::drawInMiddleView(){
    window.setView(ctx.middleView);

    drawVisibleObject(boardTileMap);

    for(const auto& stick : sticksBlue) drawVisibleObject(stick);
    for(const auto& stick : sticksRed) drawVisibleObject(stick);

    drawVisibleObject(player);
    drawVisibleObject(player2);

    drawVisibleObject(player1Text);
    drawVisibleObject(player2Text);
    drawVisibleObject(introText);
}

void GamePlayScene::drawInRightView(){
    window.setView(ctx.rightView);

    drawVisibleObject(backgroundBig);
    drawVisibleObject(backgroundBigFinal);

    if(pawnBlueBlocked){
        drawVisibleObject(pawn);
        drawVisibleObject(backgroundBigHalfBlue);
        window.draw(wallLine2);
    } else {
        window.draw(wallLine2);
        drawVisibleObject(pawn);
    }

    drawVisibleObject(endingText);
}
