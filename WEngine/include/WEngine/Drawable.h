#pragma once

#include "IRenderable.h"
#include "WEngine/Settings.h"
#include "WEngine/Entity.h"

namespace w_engine {

enum class Direction : uint8_t {
    None,
    Left,
    Right
};

/// @brief Abstract class representing renderable entity
class Drawable : public Entity, public IRenderable {
public:
    struct Config : Entity::Config {
        utils::f2v textureSize{};                ///< Size of the texture used for rendering.
        Direction direction{Direction::Right};   ///< Facing direction (Left or Right).
    };

    Drawable(Settings& settings, const Config& config);

    Direction getDirection() const { return _direction; }
    void setDirection(Direction direction) { _direction = direction; }

    int8_t getDirectionMultiplicator() const;
    static int8_t directionSign(Direction direction) noexcept;
    
    /// @brief Changes direction to opposite
    void turn();

    void onSettingsChanged() override;

protected:
    void setTextureSize(utils::f2v textureSize) { _textureSize = textureSize; }
    utils::f2v getTextureSize() const { return _textureSize; }

    SDL_Rect computeTextureViewportRect(const Camera& camera) const;
    void renderTexture(SDL_Renderer& renderer, SDL_Texture& texture, const SDL_Rect& dst) const;

private:
    utils::f2v _textureSize; ///< Size of the associated texture.
    Direction _direction;    ///< Direction for rendering (e.g. sprite flipping).
};

}
