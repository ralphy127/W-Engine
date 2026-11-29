#pragma once

#include <SDL.h>
#include "WEngine/Entity.h"

namespace w_engine {

using SpriteAnimation = uint16_t;
using SpriteFrame = uint16_t;

/// @brief Interface for animated textures provider (for sprite-type entities).
class ISpriteTextures {
public:
    virtual ~ISpriteTextures() = default;

    /// @brief Retrieves the SDL_Texture for a specific entity type, animation, and frame.
    /// @param type The type of the entity.
    /// @param animation Index of the animation.
    /// @param frame Index of the frame within the animation.
    /// @return Reference to the SDL_Texture for the specified animation frame.
    virtual SDL_Texture& getTexture(Entity::Type, SpriteAnimation, SpriteFrame) = 0;
};

}
