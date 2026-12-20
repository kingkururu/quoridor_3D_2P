#pragma once

#include <SFML/Graphics.hpp>
#include "log.hpp"

#include <string>


class GameWindow{
public: 
    GameWindow( unsigned int screenWidth, unsigned int screenHeight, std::string gameTitle, unsigned int boardRate );
    sf::RenderWindow& getWindow() { return window; } 
    ~GameWindow() = default;

private:
    sf::RenderWindow window;
};
