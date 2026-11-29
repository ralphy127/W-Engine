#include "WEngine/DynamicSpriteEntity.h"

namespace w_engine {

DynamicSpriteEntity::DynamicSpriteEntity(
    Settings& settings,
    ISpriteTextures& textures,
    const Config& config)
    : DynamicEntity(settings, config),
      _textures(textures),
      _spriteData(config.spriteData) {}

void DynamicSpriteEntity::update(float deltaTime) {
    _spriteData.updateFrame();

    DynamicEntity::update(deltaTime);
}

void DynamicSpriteEntity::render(SDL_Renderer& renderer, Camera& camera) const {
    auto& texture = _textures.getTexture(
        getType(), _spriteData.getAnimation(), _spriteData.getFrame());
    const auto textureRect = computeTextureViewportRect(camera);
    const auto& settings = getSettings();

    if (settings.showHitboxes()) {
        renderEntityHitbox(renderer, camera);
        renderWeaponHitbox(renderer, camera);
    }
    if (settings.showTextureHitboxes()) {
        renderTextureHitbox(renderer, camera, textureRect);
    }

    renderTexture(renderer, texture, textureRect);

    if (settings.showHitboxes() && showsHealthBar()) {
        renderHealthBar(renderer, camera);
    }
}

void DynamicSpriteEntity::addAttack(const AttackData& attack) {
    auto resolved = attack;
    const auto animDuration = _spriteData.getAnimationDuration(resolved.animationId);
    if (resolved.duration <= Clock::Type::duration::zero()) {
        resolved.duration = animDuration;
    }
    if (!resolved.cooldown.has_value()) {
        resolved.cooldown = animDuration;
    }
    if (!resolved.earlyChainWindow.has_value()) {
        resolved.earlyChainWindow = animDuration / 5;
    }
    DynamicEntity::addAttack(resolved);
}

void DynamicSpriteEntity::onAttackStarted(const AttackData& attack) {
    _spriteData.setAnimation(attack.animationId);
}

void DynamicSpriteEntity::tryToChangeAnimation(AnimationId animationId) {
    if (!isAttacking() && _spriteData.getAnimation() != animationId)
        _spriteData.setAnimation(animationId);
}

}
