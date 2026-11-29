#include "WEngine/RenderManager.h"

#include <Utils/SDLUtils.h>

namespace w_engine {

RenderManager::RenderManager(SDL_Window& window) {
    _renderer.reset(
        SDL_CreateRenderer(&window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));

    if (!_renderer)
        throw std::runtime_error("Failed to create SDL Renderer: " + std::string(SDL_GetError()));

    SDL_SetRenderDrawBlendMode(_renderer.get(), SDL_BLENDMODE_BLEND);

    SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Render manager created");
}

void RenderManager::setLogicalSize(const utils::i2v& logicalSize) {
    if (logicalSize.x <= 0 || logicalSize.y <= 0) {
        return;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_RenderSetIntegerScale(_renderer.get(), SDL_FALSE);
    if (SDL_RenderSetLogicalSize(_renderer.get(), logicalSize.x, logicalSize.y) != 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                    "Failed to set logical render size (%dx%d): %s",
                    logicalSize.x, logicalSize.y, SDL_GetError());
        return;
    }
    _logicalSize = logicalSize;
    SDL_LogInfo(utils::LOG_CATEGORY_SETUP,
                "Logical render resolution set to %dx%d", logicalSize.x, logicalSize.y);
}

void RenderManager::clear() const {
    if (_logicalSize.x > 0 && _logicalSize.y > 0) {
        utils::SDLUtils::setRenderDrawColor(*_renderer, utils::colors::black);
        SDL_RenderClear(_renderer.get());
        const SDL_Rect viewportRect{0, 0, _logicalSize.x, _logicalSize.y};
        utils::SDLUtils::setRenderDrawColor(*_renderer, _clearColor);
        SDL_RenderFillRect(_renderer.get(), &viewportRect);
    } else {
        utils::SDLUtils::setRenderDrawColor(*_renderer, _clearColor);
        SDL_RenderClear(_renderer.get());
    }
}

}
