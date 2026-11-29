#pragma once

#include <cstdint>
#include <Utils/SDLUtils.h>
#include "WEngine/ILayer.h"
#include "WEngine/TexturesManager.h"
#include "Camera.h"

namespace w_engine {

/// @brief Layer that scrolls at different speeds to create depth illusion.
class ParallaxLayer : public ILayer, public ISettingsObserver {
public:
    /// @brief Types of parallax layers with different depth levels.
    enum class Type { BACKGROUND, FAR, NEAR, FOREGROUND };

    ParallaxLayer(Settings&, SDL_Renderer&, Type, LevelId, float parallaxSpeed);
    ~ParallaxLayer() { _settings.unregisterObserver(*this); }

    /// @brief Renders the parallax layer with camera-based scrolling.
    void render(SDL_Renderer&, Camera&) const override;

    void onSettingsChanged() override;

    /// @brief Builds the texture file path for a given layer type and level.
    static std::string buildTexturePath(Type type, LevelId levelId);

private:
    /// @brief Gets the texture file path based on type and level.
    std::string getTexturePath() const;

    Settings& _settings;  ///< Reference to game settings.

    Type _type;           ///< Layer depth type.
    LevelId _levelId;     ///< Level identifier for texture.
    float _parallaxSpeed; ///< Speed multiplier for scrolling (<1 background, >1 foreground).
    uint32_t _tileSize;   ///< Size of tiles for scaling.
    int _texWidth{0};     ///< Cached texture width in pixels.
    int _texHeight{0};    ///< Cached texture height in pixels.
    utils::SDLUtils::TexturePtr _texture{nullptr, SDL_DestroyTexture}; ///< Layer texture.
};

}