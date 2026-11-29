#include "WEngine/EventHandler.h"

namespace w_engine {

void EventHandler::pollEvents() {
    _justPressed.clear();
    _justReleased.clear();
    _mouseJustPressed.clear();
    _mouseJustReleased.clear();
    _mouseWheelY = 0;

    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                _quitRequested = true;
                break;
            case SDL_KEYDOWN:
                if (event.key.repeat == 0)
                    _justPressed.insert(event.key.keysym.sym);
                _keyStates[event.key.keysym.sym] = true;
                break;
            case SDL_KEYUP:
                _keyStates[event.key.keysym.sym] = false;
                _justReleased.insert(event.key.keysym.sym);
                break;
            case SDL_MOUSEMOTION:
                _mousePos = {event.motion.x, event.motion.y};
                break;
            case SDL_MOUSEBUTTONDOWN:
                _mousePos = {event.button.x, event.button.y};
                _mouseButtons[event.button.button] = true;
                _mouseJustPressed.insert(event.button.button);
                break;
            case SDL_MOUSEBUTTONUP:
                _mousePos = {event.button.x, event.button.y};
                _mouseButtons[event.button.button] = false;
                _mouseJustReleased.insert(event.button.button);
                break;
            case SDL_MOUSEWHEEL:
                _mouseWheelY += event.wheel.y;
                break;
        }
    }
}

bool EventHandler::isKeyPressed(SDL_Keycode key) const {
    const auto it = _keyStates.find(key);
    return it != _keyStates.end() && it->second;
}

bool EventHandler::isKeyJustPressed(SDL_Keycode key) const {
    return _justPressed.find(key) != _justPressed.end();
}

bool EventHandler::isKeyJustReleased(SDL_Keycode key) const {
    return _justReleased.find(key) != _justReleased.end();
}

bool EventHandler::isMouseButtonPressed(uint8_t button) const {
    const auto it = _mouseButtons.find(button);
    return it != _mouseButtons.end() && it->second;
}

bool EventHandler::isMouseButtonJustPressed(uint8_t button) const {
    return _mouseJustPressed.find(button) != _mouseJustPressed.end();
}

bool EventHandler::isMouseButtonJustReleased(uint8_t button) const {
    return _mouseJustReleased.find(button) != _mouseJustReleased.end();
}

void EventHandler::resetKeyStates() {
    for (auto& [key, state] : _keyStates)
        state = false;
    _justPressed.clear();
    _justReleased.clear();
    for (auto& [btn, state] : _mouseButtons)
        state = false;
    _mouseJustPressed.clear();
    _mouseJustReleased.clear();
    _mouseWheelY = 0;
}

}
