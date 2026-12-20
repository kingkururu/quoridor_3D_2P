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
    enum Direction { NONE, LEFT, RIGHT, UP, DOWN }; // for background movement only

    Direction toDirection(const std::string& direction); // convert string from yaml to Direction
    sf::Color toSfColor(const std::string& color); // convert string from yaml to sf::Color
}

namespace Constants { // not actually "constants" in terms of being fixed, but should never be altered after being read from the config.yaml file
    extern void initialize();

    // make random positions each time
    extern sf::Vector2f makeRandomPosition(); 

    // load textures, fonts, music, and sound
    std::shared_ptr<sf::Uint8[]> createBitmask( const std::shared_ptr<sf::Texture>& texture, const sf::IntRect& rect, const float transparency = 0.0f);
    std::shared_ptr<sf::Uint8[]> createBitmaskForBottom( const std::shared_ptr<sf::Texture>& texture, const sf::IntRect& rect, const float transparency = 0.0f, int rows = 1);

    extern void printBitmaskDebug(const std::shared_ptr<sf::Uint8[]>& bitmask, unsigned int width, unsigned int height); // make visible globally for debugging purposes
    void loadAssets(); 
    void readFromYaml(const std::filesystem::path configFile); 
    void makeRectsAndBitmasks(); 

    // Game display settings
    inline float WORLD_SCALE;
    inline unsigned short WORLD_WIDTH;
    inline unsigned short WORLD_HEIGHT;
    inline unsigned short FRAME_LIMIT;
    inline std::string GAME_TITLE;
    inline sf::Vector2f VIEW_INITIAL_CENTER;
    inline float VIEW_SIZE_X;
    inline float VIEW_SIZE_Y;
    inline sf::FloatRect VIEW_RECT;
    inline unsigned short FOV;
    inline size_t RAYS_NUM;
    inline sf::Color WALL_COLOR;

    // Score settings
    inline unsigned short INITIAL_SCORE;

    // Animation settings
    inline float ANIMATION_CHANGE_TIME;
    inline short PASSTHROUGH_OFFSET;

    // Sprite and text settings
    inline unsigned short SPRITE_OUT_OF_BOUNDS_OFFSET;
    inline unsigned short SPRITE_OUT_OF_BOUNDS_ADJUSTMENT;
    inline unsigned short PLAYER_Y_POS_BOUNDS_RUN;
   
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
    inline sf::Vector2f SPRITE1_JUMP_ACCELERATION;
    inline float SPRITE1_SPEED;
    inline sf::Vector2f SPRITE1_ACCELERATION;
    inline std::shared_ptr<sf::Texture> SPRITE1_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> SPRITE1_ANIMATIONRECTS;
    inline std::vector<std::shared_ptr<sf::Uint8[]>> SPRITE1_BITMASK;

    inline short SPRITE2_INDEXMAX;
    inline short SPRITE2_ANIMATIONROWS;  
    inline std::filesystem::path SPRITE2_PATH;
    inline sf::Vector2f SPRITE2_POSITION;
    inline sf::Vector2f SPRITE2_SCALE;
    inline sf::Vector2f SPRITE2_JUMP_ACCELERATION;
    inline float SPRITE2_SPEED;
    inline sf::Vector2f SPRITE2_ACCELERATION;
    inline std::shared_ptr<sf::Texture> SPRITE2_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> SPRITE2_ANIMATIONRECTS;
    inline std::vector<std::shared_ptr<sf::Uint8[]>> SPRITE2_BITMASK;

    // in lobby scene for 1 computer
    inline short BUTTON1_INDEXMAX;
    inline short BUTTON1_ANIMATIONROWS;  
    inline std::filesystem::path BUTTON1_PATH;
    inline sf::Vector2f BUTTON1_POSITION;
    inline sf::Vector2f BUTTON1_SCALE;
    inline std::shared_ptr<sf::Texture> BUTTON1_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> BUTTON1_ANIMATIONRECTS;
    inline std::vector<std::shared_ptr<sf::Uint8[]>> BUTTON1_BITMASK;

    inline sf::Vector2f BUTTON2_POSITION;
    inline std::filesystem::path BUTTON2_PATH;
    inline std::shared_ptr<sf::Texture> BUTTON2_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<std::shared_ptr<sf::Uint8[]>> BUTTON2_BITMASK;

    // in lobby2 scene for host button
    inline short BUTTON3_INDEXMAX;
    inline short BUTTON3_ANIMATIONROWS;  
    inline std::filesystem::path BUTTON3_PATH;
    inline sf::Vector2f BUTTON3_POSITION;
    inline sf::Vector2f BUTTON3_SCALE;
    inline std::shared_ptr<sf::Texture> BUTTON3_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<sf::IntRect> BUTTON3_ANIMATIONRECTS;
    inline std::vector<std::shared_ptr<sf::Uint8[]>> BUTTON3_BITMASK;

    inline std::filesystem::path BUTTON4_PATH;
    inline std::shared_ptr<sf::Texture> BUTTON4_TEXTURE = std::make_shared<sf::Texture>();
    inline std::vector<std::shared_ptr<sf::Uint8[]>> BUTTON4_BITMASK;
    inline sf::Vector2f BUTTON4_POSITION;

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
    inline std::array<std::shared_ptr<sf::Uint8[]>, 11> BOARDTILES_BITMASK; 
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
    inline float BACKGROUNDMUSIC_ENDINGVOLUME;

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
        bool bPressed = false;
        bool mPressed = false;

        bool leftPressed = false;
        bool rightPressed = false;
        bool downPressed = false;
        bool upPressed = false;

        bool spacePressed = false;
        bool mouseClicked = false;

        // resets every flag (called at the start of each frame)
        void resetFlags() {
            gameEnd = wPressed = aPressed = sPressed = dPressed = bPressed = mPressed =
                leftPressed = rightPressed = downPressed = upPressed =
                spacePressed = mouseClicked = false;
        }
    };

    struct SceneEvents {
        bool sceneEnd = false;
        bool sceneStart = false;

        void resetFlags() {
            sceneEnd = false;
            sceneStart = false;
            log_info("Reset sceneEvents flags");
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

        bool begin = false;

        bool playerBlueTurn = false;
        bool playerRedTurn = true; // red moves first

        bool stickPlaced = false; // true if player placed a stick
        bool moved = false; // true if player moved

        void resetFlags() {
            sceneEnd = false;
            sceneStart = false;
            begin = false;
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
    float spacePressedElapsedTime {};

    // the three side-by-side views of the game scene
    sf::View leftView;
    sf::View middleView;
    sf::View rightView;

    // mouse, in the coordinates of each view
    sf::Vector2i leftViewMouseClickedPosition_i {};
    sf::Vector2f leftViewMouseClickedPosition_f {};
    sf::Vector2i middleViewMouseClickedPosition_i {};
    sf::Vector2f middleViewMouseClickedPosition_f {};
    sf::Vector2f middleViewMouseCurrentPosition_f {};
    sf::Vector2i middleViewMouseCurrentPosition_i {};
    sf::Vector2i worldMouseClickedPosition_i {};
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

    sf::FloatRect getMiddleViewBounds() const {
        return { middleView.getCenter() - middleView.getSize() / 2.0f, middleView.getSize() };
    }
};
