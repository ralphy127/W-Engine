#pragma once

#include <SDL.h>
#include <string>
#include <string_view>
#include "WEngine/Camera.h"

namespace w_engine {

using LevelId = std::uint16_t;

/// @brief Builds an asset path inside `assets/levels/level_XXX/`.
std::string buildLevelPath(LevelId levelId, std::string_view relativePath);

/// @brief Interface for renderable map layers.
class ILayer {
public:
    virtual ~ILayer() = default;

    virtual void render(SDL_Renderer&, Camera&) const = 0;
};

}
