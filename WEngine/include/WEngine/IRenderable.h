#pragma once

#include <SDL.h>
#include "WEngine/Camera.h"

namespace w_engine {

/// @brief Interface for all renderable objects.
class IRenderable {
public:
    virtual ~IRenderable() = default;

    virtual void render(SDL_Renderer&, Camera&) const = 0;
};

}
