#pragma once

#include <Utils/Logging.h>

namespace w_engine {

/// @brief Manages SDL and SDL_image initialization and cleanup.
class SDLManager {
public:
    SDLManager();
    ~SDLManager();

    SDLManager(const SDLManager&) = delete;
    SDLManager& operator=(const SDLManager&) = delete;
};

} // namespace w_engine
