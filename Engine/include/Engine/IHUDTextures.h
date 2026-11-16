#pragma once

#include "SDL.h"

namespace engine {
 
enum class HUDType {
    NONE,
    HealthBar,
    CUSTOM
};

using CustomHUDTypeId = int;

class IHUDTextures {
public:
    virtual ~IHUDTextures() = default;

    virtual SDL_Texture& getTexture(HUDType, CustomHUDTypeId customId = -1) = 0;
};

}
