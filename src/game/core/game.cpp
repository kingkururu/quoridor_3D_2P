#include "game.hpp"

#include <sstream>

// GameManager constructor sets up the window and makes the scenes
GameManager::GameManager()
    : mainWindow(Constants::WORLD_WIDTH, Constants::WORLD_HEIGHT, Constants::GAME_TITLE, Constants::FRAME_LIMIT) {
    introScene = std::make_unique<LobbyScene>(mainWindow.getWindow(), ctx);
    introScene2 = std::make_unique<Lobby2Scene>(mainWindow.getWindow(), ctx);
    gameScene = std::make_unique<GamePlayScene>(mainWindow.getWindow(), ctx);

    syncInterval = 1.0f / Constants::FRAME_LIMIT; // Sync at most once per frame

    log_info("\tGame initialized");
}

GameManager::~GameManager() {
    log_info("GameManager destructor called");
    net.cleanup(); // joins the network thread (bounded: it wakes up every 500 ms)
    log_info("GameManager destructor finished");
}

void GameManager::runGame() {
    try {
        loadScenes();

        while (mainWindow.getWindow().isOpen()) {
            countTime();

            resetFlags();

            if (isNetworkEnabled) {
                handleNetworkMessages();
                // Only sync at specified intervals to reduce network spam
                if (isHost() && net.isNetworkConnected() && ctx.globalTime - lastSyncTime >= syncInterval) {
                    syncGameState();
                    lastSyncTime = ctx.globalTime;
                }
            }

            handleEventInput();

            runScenesFlags();
        }
        log_info("\tGame Ended\n");

    } catch (const std::exception& e) {
        log_error("Exception in runGame: " + std::string(e.what()));
        mainWindow.getWindow().close();
    }
}

void GameManager::runScenesFlags() {
    bool currentlyInLobby1 = ctx.lobbyEvents.sceneStart && !ctx.lobbyEvents.sceneEnd;
    bool currentlyInLobby2 = ctx.lobby2Events.sceneStart && !ctx.lobby2Events.sceneEnd;
    bool currentlyInGame = ctx.gameScene1Flags.sceneStart && !ctx.gameScene1Flags.sceneEnd;

    // Run the active scene
    if (currentlyInLobby1) introScene->runScene();
    if (currentlyInLobby2){
        introScene2->runScene(); // runScene has to go first

        if (ctx.hostIP.empty()) ctx.hostIP = net.getLocalIP();
        if (ctx.lobby2Events.hostButtonClicked) startHosting();
        else if (ctx.lobby2Events.joinRequested) startClient();
    }
    else if (currentlyInGame) {
        updateTurnOwnership();
        gameScene->runScene();
        updateTurnOwnership(); // the turn may have changed during this frame
    }
}

// In a network game each computer controls one player; it may play while that player's turn lasts.
void GameManager::updateTurnOwnership() {
    if (!isNetworkEnabled) return;
    bool redTurn = ctx.gameScene1Flags.playerRedTurn;
    ctx.hostTurn = hostPlaysRed ? redTurn : !redTurn;
    ctx.clientTurn = !ctx.hostTurn;
}

void GameManager::loadScenes(){
    introScene->createAssets();
    gameScene->createAssets();
    introScene2->createAssets();
}

// countTime counts global time and delta time for scenes to later use in runScene
void GameManager::countTime() {
    sf::Time frameTime = ctx.clock.restart();
    ctx.deltaTime = frameTime.asSeconds();
    ctx.globalTime += ctx.deltaTime;
}

void GameManager::handleEventInput() {
    sf::RenderWindow& window = mainWindow.getWindow();
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            log_info("Window close event detected.");
            ctx.flagEvents.gameEnd = true;
            window.close();
            isNetworkEnabled = false;
            return;
        }

        if (isHost() && !net.isNetworkConnected()) return; // no inputs if client hasn't joined yet

        if (event.type == sf::Event::KeyPressed || event.type == sf::Event::KeyReleased) {
            handleKey(event.key.code, event.type == sf::Event::KeyPressed);
        }

        if (event.type == sf::Event::MouseButtonPressed) handleMouseClick();

        // mouse position (no click), used to preview walls
        if (isMyTurn()) {
            ctx.middleViewMouseCurrentPosition_f = window.mapPixelToCoords(sf::Mouse::getPosition(window), ctx.middleView);
            ctx.middleViewMouseCurrentPosition_i = static_cast<sf::Vector2i>(ctx.middleViewMouseCurrentPosition_f);
            if (isNetworkEnabled) {
                sendNetworkMessage("MOUSE_CURRENT", std::to_string(ctx.middleViewMouseCurrentPosition_f.x) + "," + std::to_string(ctx.middleViewMouseCurrentPosition_f.y));
            }
        }

        if (event.type == sf::Event::TextEntered) {
            if (event.text.unicode < 128 && event.text.unicode >= 32) {
                char inputChar = static_cast<char>(event.text.unicode);
                if (isHost() || !isNetworkEnabled) ctx.inputText += inputChar;
                sendNetworkMessage("TEXT_INPUT", std::string(1, inputChar));

            } else if (event.text.unicode == '\r' || event.text.unicode == '\n') {
                ctx.lobby2Events.joinRequested = true; // Enter: join the typed IP

            } else if (event.text.unicode == 8 && !ctx.inputText.empty()) {
                if (isHost() || !isNetworkEnabled) ctx.inputText.pop_back();
                sendNetworkMessage("TEXT_BACKSPACE", "");
            }
        }
    }
}

// Game keys only count on this computer's turn; they are applied here and sent to the other player.
void GameManager::handleKey(sf::Keyboard::Key key, bool isPressed) {
    bool* flag = nullptr;
    std::string name;
    switch (key) {
        case sf::Keyboard::W:     flag = &ctx.flagEvents.wPressed;     name = "W"; break;
        case sf::Keyboard::A:     flag = &ctx.flagEvents.aPressed;     name = "A"; break;
        case sf::Keyboard::S:     flag = &ctx.flagEvents.sPressed;     name = "S"; break;
        case sf::Keyboard::D:     flag = &ctx.flagEvents.dPressed;     name = "D"; break;
        case sf::Keyboard::Space: flag = &ctx.flagEvents.spacePressed; name = "SPACE"; break;
        case sf::Keyboard::B:     ctx.flagEvents.bPressed = isPressed; return;
        case sf::Keyboard::M:     ctx.flagEvents.mPressed = isPressed; return;
        default: return;
    }

    if (!isMyTurn()) return;
    *flag = isPressed;
    sendNetworkMessage("INPUT_STATE", name + ":" + (isPressed ? "1" : "0"));
}

void GameManager::updateMouseClickPositions(sf::Vector2f worldPos) {
    sf::RenderWindow& window = mainWindow.getWindow();
    ctx.worldMouseClickedPosition_f = worldPos;
    ctx.worldMouseClickedPosition_i = static_cast<sf::Vector2i>(worldPos);

    // the same click in the coordinates of the left and middle views
    sf::Vector2i pixel = window.mapCoordsToPixel(worldPos, sf::View(sf::FloatRect(0.f, 0.f, Constants::WORLD_WIDTH, Constants::WORLD_HEIGHT)));
    ctx.leftViewMouseClickedPosition_f = window.mapPixelToCoords(pixel, ctx.leftView);
    ctx.leftViewMouseClickedPosition_i = static_cast<sf::Vector2i>(ctx.leftViewMouseClickedPosition_f);
    ctx.middleViewMouseClickedPosition_f = window.mapPixelToCoords(pixel, ctx.middleView);
    ctx.middleViewMouseClickedPosition_i = static_cast<sf::Vector2i>(ctx.middleViewMouseClickedPosition_f);

    ctx.flagEvents.mouseClicked = true;
}

void GameManager::handleMouseClick() {
    if (isNetworkEnabled && (!net.isNetworkConnected() || !isMyTurn())) return;

    sf::RenderWindow& window = mainWindow.getWindow();
    sf::View entireScreenView(sf::FloatRect(0.f, 0.f, Constants::WORLD_WIDTH, Constants::WORLD_HEIGHT));
    sf::Vector2f worldPosAbsolute = window.mapPixelToCoords(sf::Mouse::getPosition(window), entireScreenView);

    updateMouseClickPositions(worldPosAbsolute);
    sendNetworkMessage("MOUSE_CLICK", std::to_string(worldPosAbsolute.x) + "," + std::to_string(worldPosAbsolute.y));
}

void GameManager::resetFlags(){
    ctx.flagEvents.resetFlags();
}

void GameManager::startHosting() {
    if (isNetworkEnabled) return;

    if (net.runHost(NETWORK_PORT)) {
        isNetworkEnabled = true;
        networkRole = NetworkRole::HOST;
        hostPlaysRed = ctx.gameScene1Flags.playerRedTurn;
        ctx.hostIP = net.getLocalIP();
        log_info("Starting host on port " + std::to_string(NETWORK_PORT));
    }
    else log_error("failed to start as host");
}

void GameManager::startClient() {
    ctx.lobby2Events.joinRequested = false; // one attempt per Enter press
    if (isNetworkEnabled) return;
    if (!protocol::isValidIPv4(ctx.inputText)) {
        log_warning("Not a valid IPv4 address: " + ctx.inputText);
        return;
    }

    if (net.runClient(ctx.inputText, NETWORK_PORT)) {
        isNetworkEnabled = true;
        networkRole = NetworkRole::CLIENT;
        hostPlaysRed = ctx.gameScene1Flags.playerRedTurn;
        ctx.lobby2Events.sceneEnd = true;
        ctx.lobby2Events.sceneStart = false;
        ctx.gameScene1Flags.sceneStart = true;
    }
}

void GameManager::handleNetworkMessages() {
    while (net.hasMessages()) {
        NetworkMessage msg = net.getNextMessage();
        try {
            processNetworkMessage(msg);
        } catch (const std::exception& e) {
            log_warning("Ignoring malformed network message '" + msg.type + "': " + e.what());
        }
    }
}

void GameManager::processNetworkMessage(const NetworkMessage& msg) {
    if (msg.type == "INPUT_STATE") {
        // "KEY:STATE"
        size_t colonPos = msg.data.find(':');
        if (colonPos == std::string::npos) return;
        std::string key = msg.data.substr(0, colonPos);
        bool state = msg.data.compare(colonPos + 1, 1, "1") == 0;

        if (key == "W") ctx.flagEvents.wPressed = state;
        else if (key == "S") ctx.flagEvents.sPressed = state;
        else if (key == "A") ctx.flagEvents.aPressed = state;
        else if (key == "D") ctx.flagEvents.dPressed = state;
        else if (key == "SPACE") ctx.flagEvents.spacePressed = state;
    }
    else if (msg.type == "SCENE_STATE") {
        // Only clients should apply remote scene state
        if (networkRole != NetworkRole::CLIENT) return;
        if (msg.data == "LOBBY") {
            ctx.lobbyEvents.sceneStart = true;
            ctx.lobbyEvents.sceneEnd = false;
            ctx.gameScene1Flags.sceneStart = false;
            ctx.gameScene1Flags.sceneEnd = true;
        } else if (msg.data == "GAME") {
            ctx.gameScene1Flags.sceneStart = true;
            ctx.gameScene1Flags.sceneEnd = false;
            ctx.lobbyEvents.sceneStart = false;
            ctx.lobbyEvents.sceneEnd = true;
        }
    }
    else if (msg.type == "GAME_STATE_SYNC") {
        // Only clients should apply remote game state
        if (networkRole == NetworkRole::CLIENT) applyRemoteGameState(deserializeGameState(msg.data));
    }
    else if (msg.type == "MOUSE_CLICK") {
        // "x,y" in whole-window coordinates
        if (auto pos = protocol::parseFloatPair(msg.data)) updateMouseClickPositions({pos->first, pos->second});
    }
    else if (msg.type == "MOUSE_CURRENT") {
        // "x,y" in middle-view coordinates
        if (auto pos = protocol::parseFloatPair(msg.data)) {
            ctx.middleViewMouseCurrentPosition_f = {pos->first, pos->second};
            ctx.middleViewMouseCurrentPosition_i = static_cast<sf::Vector2i>(ctx.middleViewMouseCurrentPosition_f);
        }
    }
    else if (msg.type == "TEXT_INPUT") {
        ctx.inputText += msg.data;
    }
    else if (msg.type == "TEXT_BACKSPACE") {
        if (!ctx.inputText.empty()) ctx.inputText.pop_back();
    }
    else if (msg.type == "TEXT_STATE_SYNC") {
        if (networkRole == NetworkRole::CLIENT) ctx.inputText = msg.data;
    }
}

void GameManager::sendNetworkMessage(const std::string& type, const std::string& data) {
    if (!isNetworkEnabled || !net.isNetworkConnected()) return;

    NetworkMessage msg;
    msg.type = type;
    msg.sender = isHost() ? "HOST" : "CLIENT";
    msg.data = data;

    net.sendMessage(msg);
}

// The host sends its clock, mouse and text state to the client. Key and click flags are not
// part of it: those travel once each, as INPUT_STATE / MOUSE_CLICK messages.
void GameManager::syncGameState() {
    GameState state;
    state.globalTime = ctx.globalTime;
    state.worldMousePos = ctx.worldMouseClickedPosition_f;
    state.middleViewMousePos = ctx.middleViewMouseClickedPosition_f;
    state.middleViewMousePosCurr = ctx.middleViewMouseCurrentPosition_f;
    state.inputText = ctx.inputText;

    sendNetworkMessage("GAME_STATE_SYNC", serializeGameState(state));
}

void GameManager::applyRemoteGameState(const GameState& remoteState) {
    ctx.globalTime = remoteState.globalTime;
    ctx.worldMouseClickedPosition_f = remoteState.worldMousePos;
    ctx.middleViewMouseClickedPosition_f = remoteState.middleViewMousePos;
    ctx.middleViewMouseCurrentPosition_f = remoteState.middleViewMousePosCurr;
    ctx.inputText = remoteState.inputText;
}

// "time;x,y;x,y;x,y;text" (the text goes last, so a ';' inside it is harmless)
std::string GameManager::serializeGameState(const GameState& state) {
    auto pair = [](sf::Vector2f v) { return std::to_string(v.x) + "," + std::to_string(v.y); };
    return std::to_string(state.globalTime) + ";" + pair(state.worldMousePos) + ";" +
           pair(state.middleViewMousePos) + ";" + pair(state.middleViewMousePosCurr) + ";" + state.inputText;
}

// Fields that fail to parse keep the client's current value
GameManager::GameState GameManager::deserializeGameState(const std::string& data) {
    GameState state;
    state.globalTime = ctx.globalTime;
    state.worldMousePos = ctx.worldMouseClickedPosition_f;
    state.middleViewMousePos = ctx.middleViewMouseClickedPosition_f;
    state.middleViewMousePosCurr = ctx.middleViewMouseCurrentPosition_f;
    state.inputText = ctx.inputText;

    std::stringstream ss(data);
    std::string token;

    if (std::getline(ss, token, ';')) {
        if (auto time = protocol::parseFloat(token)) state.globalTime = *time;
    }
    for (sf::Vector2f* target : {&state.worldMousePos, &state.middleViewMousePos, &state.middleViewMousePosCurr}) {
        if (!std::getline(ss, token, ';')) return state;
        if (auto pos = protocol::parseFloatPair(token)) *target = {pos->first, pos->second};
    }
    if (std::getline(ss, token)) state.inputText = token;
    else state.inputText.clear();

    return state;
}
