#include "WEngine/SDLManager.h"

#include <stdexcept>
#include <string>
#include <SDL.h>
#include <SDL_image.h>

namespace w_engine {

SDLManager::SDLManager() {
    constexpr Uint32 initFlags =
        SDL_INIT_TIMER |
        SDL_INIT_VIDEO |
        SDL_INIT_EVENTS |
        SDL_INIT_SENSOR;

    if (SDL_Init(initFlags) != 0) {
        throw std::runtime_error(
            std::string("Failed to initialize SDL: ") + SDL_GetError());
    }

    constexpr int wantedImgFlags = IMG_INIT_PNG;
    const int inittedImgFlags = IMG_Init(wantedImgFlags);
    if ((inittedImgFlags & wantedImgFlags) != wantedImgFlags) {
        SDL_Quit();
        throw std::runtime_error(
            std::string("Failed to initialize SDL_image (PNG): ") + IMG_GetError());
    }

    SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "SDL manager created");
}

SDLManager::~SDLManager() {
    IMG_Quit();
    SDL_Quit();

    SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "SDL manager destroyed");
}

} // namespace w_engine
