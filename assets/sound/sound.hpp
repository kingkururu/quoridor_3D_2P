//
//  sound.hpp
//  sfmlgame3
//
//
#pragma once

#include <SFML/Audio.hpp>
#include <memory>
#include <string>
#include <stdexcept>

#include "log.hpp"


class SoundClass{
public:
    explicit SoundClass(std::weak_ptr<sf::SoundBuffer> soundBuffer, float volume);
    sf::Sound& returnSound() { return *sound; }
    const sf::Sound& returnSound() const { return *sound; }
    ~SoundClass() = default; 

protected:
    std::weak_ptr<sf::SoundBuffer> soundBuffer;
    std::unique_ptr<sf::Sound> sound;
};

class MusicClass {
public:
    MusicClass(std::unique_ptr<sf::Music> musicLoad, float volume);
    sf::Music& returnMusic() { return *music; }

private:
    std::unique_ptr<sf::Music> music;
};

