//
//  sound.cpp
//  sfmlgame3
//
//

#include "sound.hpp"

// Sound class constructor, sets the buffer and volume 
SoundClass::SoundClass(std::weak_ptr<sf::SoundBuffer> soundBuffer, float volume)
    : soundBuffer(soundBuffer), sound(std::make_unique<sf::Sound>()) {
    try {
        auto soundBuff = soundBuffer.lock();
        if (!soundBuff) {
            throw std::runtime_error("Failed loading sound buffer");
        }
        sound->setBuffer(*soundBuff);
        sound->setVolume(volume); 

        log_info("Sound initialized successfully");

    } catch (const std::exception& e) {
        log_error(e.what());  // Use spdlog to log the error
        soundBuffer.reset();
        sound.reset(); 
    }
}

// Music class constructor, takes in and sets music pointer and volume 
MusicClass::MusicClass(std::unique_ptr<sf::Music> musicLoad, float volume)
    : music(std::move(musicLoad)) {
    try {
        if (!music) {
            throw std::runtime_error("Error loading music");
        }
        music->setVolume(volume);
        music->setLoop(true);  

        log_info("Music initialized successfully, volume is " + std::to_string(volume)); 
    } catch (const std::exception& e) {
        log_error(e.what()); 
        music.reset();  
    }
}
