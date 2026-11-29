#pragma once

#include <SDL.h>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <Utils/Logging.h>
#include <Utils/i2v.h>

namespace w_engine {

class EventHandler {
public:
    EventHandler() { SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Event handler created"); }
    ~EventHandler() { SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "Event handler destroyed"); }
    
    /// @brief Polls SDL events and updates internal key and mouse state maps.
    /// Should be called once per frame to process new input.
    void pollEvents();

    const std::unordered_map<SDL_Keycode, bool>& getKeyStates() const { return _keyStates; }
    
    /// @brief Clears the internal key and mouse state maps.
    void resetKeyStates();

    /// @brief Checks if a specific key is currently marked as pressed (held).
    bool isKeyPressed(SDL_Keycode) const;

    /// @brief Checks if a key was pressed down in this exact frame (no key-repeat).
    bool isKeyJustPressed(SDL_Keycode) const;

    /// @brief Checks if a key was released in this exact frame.
    bool isKeyJustReleased(SDL_Keycode) const;

    /// @brief Checks if any of the specified keys is currently pressed.
    template<typename... Keys>
    bool isAnyKeyPressed(Keys... keys) const { return (... || isKeyPressed(keys)); }

    /// @brief Checks if any of the specified keys was just pressed this frame.
    template<typename... Keys>
    bool isAnyKeyJustPressed(Keys... keys) const { return (... || isKeyJustPressed(keys)); }

    /// @brief Checks if any of the specified keys was just released this frame.
    template<typename... Keys>
    bool isAnyKeyJustReleased(Keys... keys) const { return (... || isKeyJustReleased(keys)); }

    /// @brief Current mouse cursor position in window pixels.
    utils::i2v getMousePos() const { return _mousePos; }

    /// @brief Mouse wheel vertical scroll delta for the current frame.
    int getMouseWheelY() const { return _mouseWheelY; }

    /// @brief Checks if a mouse button (e.g. SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT) is held.
    bool isMouseButtonPressed(uint8_t button) const;

    /// @brief Checks if a mouse button was pressed down in this exact frame.
    bool isMouseButtonJustPressed(uint8_t button) const;

    /// @brief Checks if a mouse button was released in this exact frame.
    bool isMouseButtonJustReleased(uint8_t button) const;

    bool isQuitRequested() const { return _quitRequested; }

private:
    std::unordered_map<SDL_Keycode, bool> _keyStates{};
    std::unordered_set<SDL_Keycode> _justPressed{};
    std::unordered_set<SDL_Keycode> _justReleased{};

    utils::i2v _mousePos{0, 0};
    int _mouseWheelY{0};
    std::unordered_map<uint8_t, bool> _mouseButtons{};
    std::unordered_set<uint8_t> _mouseJustPressed{};
    std::unordered_set<uint8_t> _mouseJustReleased{};

    bool _quitRequested{}; ///< True if SDL_QUIT event is raised
};

}
