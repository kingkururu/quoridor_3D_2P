#pragma once

#include <memory>
#include <string>
#include <SFML/Graphics.hpp>

#include "globals.hpp"
#include "scenes.hpp"
#include "network.hpp"

class GameManager {
public:
    GameManager();
    ~GameManager();

    void loadScenes();
    void runGame();
    void runScenesFlags();
    void resetFlags();

private:
    static constexpr int NETWORK_PORT = 8080;

    void countTime();
    void handleEventInput();
    void handleKey(sf::Keyboard::Key key, bool isPressed);
    void handleMouseClick();
    void updateMouseClickPositions(sf::Vector2f worldPos);

    GameWindow mainWindow;
    GameContext ctx; // declared before the scenes, which keep a reference to it
    std::unique_ptr<GamePlayScene> gameScene;
    std::unique_ptr<LobbyScene> introScene; // lobby
    std::unique_ptr<Lobby2Scene> introScene2;

    // networking. Without a connection the game is played on one computer.
    NetworkManager net;
    bool isNetworkEnabled = false;
    NetworkRole networkRole = NetworkRole::NONE;
    float lastSyncTime = 0.0f;
    float syncInterval = 0.0f;
    bool hostPlaysRed = true; // the host plays the player who moves first

    struct GameState {
        float globalTime {};
        sf::Vector2f worldMousePos;
        sf::Vector2f middleViewMousePos;
        sf::Vector2f middleViewMousePosCurr;
        std::string inputText;
    };

    bool isHost() const { return networkRole == NetworkRole::HOST; }
    // true if this computer may play now: always offline, only on our turn online
    bool isMyTurn() const { return !isNetworkEnabled || (isHost() ? ctx.hostTurn : ctx.clientTurn); }
    void updateTurnOwnership();

    void syncGameState();
    void applyRemoteGameState(const GameState& remoteState);
    std::string serializeGameState(const GameState& state);
    GameState deserializeGameState(const std::string& data);
    void startHosting();
    void startClient();
    void handleNetworkMessages();
    void processNetworkMessage(const NetworkMessage& msg);
    void sendNetworkMessage(const std::string& type, const std::string& data);
};
