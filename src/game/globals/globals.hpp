//
//  globals.hpp
//
//

#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "log.hpp"

namespace SpriteComponents {
    sf::Color toSfColor(const std::string& color); // convert string from yaml to sf::Color
}

namespace Constants { // not actually "constants" in terms of being fixed, but should never be altered after being read from the config.yaml file
    extern void initialize();

    // load textures, fonts, music, and sound
    void loadAssets(); 
    void readFromYaml(const std::filesystem::path configFile); 
    void makeRects(); 

    // Game display settings
    inline unsigned short WORLD_WIDTH;
    inline unsigned short WORLD_HEIGHT;
    inline unsigned short FRAME_LIMIT;
    inline std::string GAME_TITLE;
    inline float VIEW_SIZE_X;
    inline float VIEW_SIZE_Y;
    inline unsigned short FOV;
    inline size_t RAYS_NUM;
    inline sf::Color WALL_COLOR;

    // Animation settings
    inline float ANIMATION_CHANGE_TIME;
   
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////// Lobby Scene ///////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // Text settings
    inline unsigned short LOBBYTEXT_SIZE;
    inline std::filesystem::path LOBBYTEXT_PATH;
    inline std::string LOBBYTEXT_MESSAGE;
    inline sf::Vector2f LOBBYTEXT_POSITION;
    inline sf::Color LOBBYTEXT_COLOR;
    inline std::shared_ptr<sf::Font> LOBBYTEXT_FONT = std::make_shared<sf::Font>(); 

    inline unsigned short HOSTCODETEXT_SIZE;
    inline std::string HOSTCODETEXT_MESSAGE;
    inline sf::Vector2f HOSTCODETEXT_POSITION;
    inline sf::Color HOSTCODETEXT_COLOR;

    inline sf::Vector2f HOSTIPTEXT_POSITION;
    inline unsigned short HOSTIPTEXT_SIZE;
    inline sf::Color HOSTIPTEXT_COLOR;

    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////// Game Play Scene 1 /////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // player paths and settings
    inline short SPRITE1_INDEXMAX;
    inline short SPRITE1_ANIMATIONROWS;  
    inline std::filesystem::path SPRITE1_PATH;
    inline sf::Vector2f SPRITE1_POSITION;
    inline sf::Vector2f SPRITE1_SCALE;
    inline float SPRITE1_SPEED;
    inline sf::Vector2f SPRITE1_ACCELERATION;
    inline std::shared_ptr<sf::Texture> SPRITE1_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> SPRITE1_ANIMATIONRECTS;

    inline short SPRITE2_INDEXMAX;
    inline short SPRITE2_ANIMATIONROWS;  
    inline std::filesystem::path SPRITE2_PATH;
    inline sf::Vector2f SPRITE2_POSITION;
    inline sf::Vector2f SPRITE2_SCALE;
    inline float SPRITE2_SPEED;
    inline sf::Vector2f SPRITE2_ACCELERATION;
    inline std::shared_ptr<sf::Texture> SPRITE2_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> SPRITE2_ANIMATIONRECTS;

    // in lobby scene for 1 computer
    inline short BUTTON1_INDEXMAX;
    inline short BUTTON1_ANIMATIONROWS;  
    inline std::filesystem::path BUTTON1_PATH;
    inline sf::Vector2f BUTTON1_POSITION;
    inline sf::Vector2f BUTTON1_SCALE;
    inline std::shared_ptr<sf::Texture> BUTTON1_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> BUTTON1_ANIMATIONRECTS;

    inline sf::Vector2f BUTTON2_POSITION;
    inline std::filesystem::path BUTTON2_PATH;
    inline std::shared_ptr<sf::Texture> BUTTON2_TEXTURE = std::make_shared<sf::Texture>();

    // in lobby2 scene for host button
    inline short BUTTON3_INDEXMAX;
    inline short BUTTON3_ANIMATIONROWS;  
    inline std::filesystem::path BUTTON3_PATH;
    inline sf::Vector2f BUTTON3_POSITION;
    inline sf::Vector2f BUTTON3_SCALE;
    inline std::shared_ptr<sf::Texture> BUTTON3_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> BUTTON3_ANIMATIONRECTS;

    // pawn paths and settings
    inline std::filesystem::path PAWN1_PATH;
    inline sf::Vector2f PAWN1_POSITION;
    inline sf::Vector2f PAWN1_SCALE;
    inline std::shared_ptr<sf::Texture> PAWN1_TEXTURE = std::make_shared<sf::Texture>();

    inline std::filesystem::path PAWN2_PATH;
    inline sf::Vector2f PAWN2_POSITION;
    inline sf::Vector2f PAWN2_SCALE;
    inline std::shared_ptr<sf::Texture> PAWN2_TEXTURE = std::make_shared<sf::Texture>();

    inline unsigned short const STICKS_NUMBER = 20; // always 20 sticks in the game
    inline std::filesystem::path STICK_PATH;
    inline float STICK_SPACING;
    inline sf::Vector2f STICK_STARTING_POSITION; // starting position of the first stick
    inline float RIGHTSTICK_OFFSET_X; // offset for right stick
    inline float RIGHTSTICK_OFFSET_Y; // offset for right stick
    inline std::array<sf::Vector2f, STICKS_NUMBER> STICK_POSITIONSRED; 
    inline std::array<sf::Vector2f, STICKS_NUMBER> STICK_POSITIONSBLUE;
    inline sf::Vector2f STICK_SCALE;
    inline std::shared_ptr<sf::Texture> STICK_TEXTURE = std::make_shared<sf::Texture>();

    // Background (in the big view) paths and settings
    inline std::filesystem::path BACKGROUNDBIG_PATH;
    inline sf::Vector2f BACKGROUNDBIG_POSITION;
    inline sf::Vector2f BACKGROUNDBIG_SCALE;
    inline std::shared_ptr<sf::Texture> BACKGROUNDBIG_TEXTURE = std::make_shared<sf::Texture>();
    inline std::filesystem::path BACKGROUNDBIGFINAL_PATH;
    inline sf::Vector2f BACKGROUNDBIGFINAL_POSITION;
    inline sf::Vector2f BACKGROUNDBIGFINAL_SCALE;
    inline std::shared_ptr<sf::Texture> BACKGROUNDBIGFINAL_TEXTURE = std::make_shared<sf::Texture>();
    inline std::filesystem::path BACKGROUNDBIGHALF_PATH;
    inline sf::Vector2f BACKGROUNDBIGHALF_POSITION;
    inline sf::Vector2f BACKGROUNDBIGHALF_SCALE;
    inline std::shared_ptr<sf::Texture> BACKGROUNDBIGHALF_TEXTURE = std::make_shared<sf::Texture>();
    
    inline std::filesystem::path BACKGROUND1_PATH;
    inline std::filesystem::path BACKGROUND2_PATH;
    inline std::shared_ptr<sf::Texture> BACKGROUND1_TEXTURE = std::make_shared<sf::Texture>();
    inline std::shared_ptr<sf::Texture> BACKGROUND2_TEXTURE = std::make_shared<sf::Texture>();

    // Board tile settings
    inline std::filesystem::path BOARDTILES_PATH;
    inline size_t PATH_TILE_INDEX;
    inline size_t P1_GOAL_TILE_INDEX;
    inline size_t P2_GOAL_TILE_INDEX;
    inline size_t BLANKWALL_TILE_INDEX; // for single space between stick and path
    inline size_t BLANKP1_INDEX; 
    inline size_t BLANKP2_INDEX;
    inline size_t WALL_TILEX_INDEX; // horizontal wall tile  
    inline size_t WALL_TILEY_INDEX; // vertical wall tile 
    inline size_t WALL_INDEX;
    inline size_t WALLBLANK_INDEX; // horizontal wall tile  
    inline size_t WALLTOP_INDEX; // vertical wall tile 
    inline float TILE_THRESHOLD; // threshold for tile movement

    inline sf::Vector2f BOARDTILES_SCALE;
    inline std::shared_ptr<sf::Texture> BOARDTILES_TEXTURE = std::make_shared<sf::Texture>();
    inline std::array<sf::IntRect, 11> BOARDTILES_RECTS; 
    inline size_t BOARDTILES_ROW;
    inline size_t BOARDTILES_COL;

    // Text settings
    inline unsigned short TEXT_SIZE;
    inline std::filesystem::path TEXT_PATH;
    inline std::string TEXT_MESSAGE;
    inline sf::Vector2f TEXT_POSITION;
    inline sf::Color TEXT_COLOR;
    inline std::shared_ptr<sf::Font> TEXT_FONT = std::make_shared<sf::Font>(); 

    inline unsigned short SCORETEXT_SIZE;
    inline std::string SCORETEXT_MESSAGE;
    inline sf::Vector2f SCORETEXT_POSITION;
    inline sf::Color SCORETEXT_COLOR;

    inline unsigned short ENDINGTEXT_SIZE;
    inline std::string ENDINGTEXT_MESSAGE;
    inline sf::Vector2f ENDINGTEXT_POSITION;
    inline sf::Color ENDINGTEXT_COLOR;

    inline unsigned short PLAYER1TEXT_SIZE;
    inline std::string PLAYER1TEXT_MESSAGE;
    inline sf::Vector2f PLAYER1TEXT_POSITION;
    inline sf::Color PLAYER1TEXT_COLOR; 

    inline unsigned short PLAYER2TEXT_SIZE;
    inline std::string PLAYER2TEXT_MESSAGE;
    inline sf::Vector2f PLAYER2TEXT_POSITION;
    inline sf::Color PLAYER2TEXT_COLOR;

    // Music settings
    inline std::filesystem::path BACKGROUNDMUSIC_PATH;
    inline float BACKGROUNDMUSIC_VOLUME;
    inline std::unique_ptr<sf::Music> BACKGROUNDMUSIC_MUSIC = std::make_unique<sf::Music>(); 
    inline bool BACKGROUNDMUSIC_LOOP;

    // Sound settings
    inline std::filesystem::path BUTTONCLICKSOUND_PATH;
    inline float BUTTONCLICKSOUND_VOLUME;
    inline std::shared_ptr<sf::SoundBuffer> BUTTONCLICK_SOUNDBUFF = std::make_shared<sf::SoundBuffer>();
}

// Flag structs: what happened this frame (FlagEvents) and where each scene is (the rest).
namespace FlagSystem {

    struct FlagEvents {
        // game states
        bool gameEnd = false;

        // keyboard inputs
        bool wPressed = false;
        bool aPressed = false;
        bool sPressed = false;
        bool dPressed = false;

        bool mouseClicked = false;

        // resets every flag (called at the start of each frame)
        void resetFlags() {
            gameEnd = wPressed = aPressed = sPressed = dPressed = mouseClicked = false;
        }
    };

    struct LobbyEvents {
        bool sceneEnd = false;
        bool sceneStart = true; // the game opens in the lobby

        void resetFlags() {
            sceneEnd = false;
            sceneStart = false;
            log_info("Reset LobbyEvents flags");
        }
    };

    struct Lobby2Events {
        bool sceneEnd = false;
        bool sceneStart = false;
        bool hostButtonClicked = false;
        bool joinRequested = false; // Enter was pressed after typing the host's IP

        void resetFlags() {
            sceneEnd = false;
            sceneStart = false;
            hostButtonClicked = false;
            joinRequested = false;
            log_info("Reset Lobby2Events flags");
        }
    };

    struct GameSceneEvents1 {
        bool sceneEnd = false;
        bool sceneStart = false;

        bool playerBlueTurn = false;
        bool playerRedTurn = true; // red moves first

        bool stickPlaced = false; // true if player placed a stick
        bool moved = false; // true if player moved

        void resetFlags() {
            sceneEnd = false;
            sceneStart = false;
            playerBlueTurn = false;
            playerRedTurn = true;
            stickPlaced = false;
            moved = false;
            log_info("Reset GameSceneEvents1 flags");
        }
    };
}

// State shared by the game manager, the scenes and the network code. GameManager owns
// the only instance and hands a reference to each scene, so nothing here is global.
struct GameContext {
    // time
    sf::Clock clock;
    float globalTime {};
    float deltaTime {};

    // the three side-by-side views of the game scene
    sf::View leftView;
    sf::View middleView;
    sf::View rightView;

    // mouse, in the coordinates of each view
    sf::Vector2f middleViewMouseClickedPosition_f {};
    sf::Vector2f middleViewMouseCurrentPosition_f {};
    sf::Vector2f worldMouseClickedPosition_f {};

    // lobby text input and networking
    std::string inputText;
    std::string hostIP;
    bool hostTurn = false; // in a network game: whether the host / the client may play now
    bool clientTurn = false;

    // flags
    FlagSystem::FlagEvents flagEvents;
    FlagSystem::LobbyEvents lobbyEvents;
    FlagSystem::Lobby2Events lobby2Events;
    FlagSystem::GameSceneEvents1 gameScene1Flags;
};
