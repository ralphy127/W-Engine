#pragma once

#include "WEngine/DynamicEntity.h"
#include "WEngine/ISpriteTextures.h"
#include "WEngine/SpriteData.h"

namespace w_engine {

/// @brief Represents dynamic entity rendered using spritesheet. Can perform attacks, has health.
class DynamicSpriteEntity : public DynamicEntity {
public:
    /// @brief Configuration struct used to initialize a DynamicSpriteEntity.
    struct Config : DynamicEntity::Config {
        SpriteData spriteData; ///< Initial sprite animation data.
    };

    DynamicSpriteEntity(Settings&, ISpriteTextures&, const Config&);

    /// @brief Updates entity's logic based on the elapsed time.
    void update(float deltaTime) override;

    void render(SDL_Renderer&, Camera&) const override;

protected:
    /// @brief Registers an attack, deriving duration and cooldown from SpriteData when unset.
    void addAttack(const AttackData& attack) override;

    void onAttackStarted(const AttackData& attack) override;

    SpriteData& getSpriteData() { return _spriteData; }
    const SpriteData& getSpriteData() const { return _spriteData; }

    void tryToChangeAnimation(AnimationId);

private:
    ISpriteTextures& _textures; ///< Sprite textures provider.
    SpriteData _spriteData;     ///< Sprite properties.
};

}
