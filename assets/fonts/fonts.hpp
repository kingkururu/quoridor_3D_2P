//
//  fonts.hpp
//  sfml game template
//
//
#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <stdexcept>

#include "log.hpp"


class TextClass : public sf::Drawable {
public:
    explicit TextClass(sf::Vector2f position, unsigned int size, sf::Color color, std::weak_ptr<sf::Font> font, const std::string& testMessage);
    ~TextClass() = default;
    bool getVisibleState() const { return visibleState; }
    void setVisibleState(bool VisibleState){ visibleState = VisibleState; }
    void updateText(const std::string& newText); 

    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override { if (visibleState && text) target.draw(*text, states); }

private:
    sf::Vector2f position {};
    sf::Color color {};
    std::weak_ptr<sf::Font> font; 
    std::unique_ptr<sf::Text> text;
    bool visibleState = true;
};


