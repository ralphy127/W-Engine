#include "WEngine/WindowManager.h"

#include <SDL_video.h>
#include <stdexcept>
#include <string>

namespace w_engine {

WindowManager::WindowManager(Settings& settings) 
    : _settings(settings),
      _window(nullptr, SDL_DestroyWindow) {

    _fullscreen = _settings.isFullscreen();
    _configuredWindowSize = _settings.getWindowSize();
    if (_fullscreen) {
        initFullScreenWindowDimensions();
    } else {
        _windowSize = _configuredWindowSize;
    }

    auto flags = _fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0;
    flags |= SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    const auto windowPos = _settings.getWindowPos();

    resetWindow(
        _settings.getTitle(),
        windowPos.x,
        windowPos.y,
        _windowSize.x,
        _windowSize.y,
        flags);

    _settings.registerObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Window manager created");
}

WindowManager::~WindowManager() { 
    _settings.unregisterObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "Window manager destroyed");
}

void WindowManager::setWindowSize(const utils::i2v& windowSize) {
    if (windowSize.x <= 0 || windowSize.y <= 0) {
        throw std::invalid_argument("Window size must be positive");
    }

    _windowSize = windowSize;
    SDL_SetWindowSize(_window.get(), windowSize.x, windowSize.y);
}

void WindowManager::onSettingsChanged() {
    const auto newFullscreen = _settings.isFullscreen();
    const auto newWindowSize = _settings.getWindowSize();

    if (newFullscreen != _fullscreen) {
        _fullscreen = newFullscreen;
        const Uint32 fullscreenFlag = _fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0;
        if (SDL_SetWindowFullscreen(_window.get(), fullscreenFlag) != 0) {
            throw std::runtime_error(
                "Failed to toggle SDL Window fullscreen: " + std::string(SDL_GetError()));
        }

        if (_fullscreen) {
            initFullScreenWindowDimensions();
        } else {
            _configuredWindowSize = newWindowSize;
            setWindowSize(_configuredWindowSize);
        }
        return;
    }

    if (newWindowSize != _configuredWindowSize) {
        _configuredWindowSize = newWindowSize;
        if (!_fullscreen) {
            setWindowSize(_configuredWindowSize);
        }
    }
}

void WindowManager::initFullScreenWindowDimensions() {
    SDL_DisplayMode displayMode;
    if (SDL_GetCurrentDisplayMode(0, &displayMode)) 
        throw std::runtime_error(std::string("Failed to initialize window dimensions: ")
                                 + SDL_GetError());
    
    if (displayMode.w <= 0 || displayMode.h <= 0)
        throw std::runtime_error(std::string("Failed to initialize window dimensions: ")
                                 + SDL_GetError());

    _windowSize = utils::i2v(displayMode.w, displayMode.h);
}

void WindowManager::resetWindow(
    const std::string& title,
    uint32_t x,
    uint32_t y,
    uint32_t w,
    uint32_t h,
    uint32_t flags) {

    _window.reset(SDL_CreateWindow(title.c_str(), x, y, w, h, flags));

    if (!_window)
        throw std::runtime_error("Failed to create SDL Window: " + std::string(SDL_GetError()));
}

}
