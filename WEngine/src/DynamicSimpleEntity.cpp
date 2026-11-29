#include "WEngine/DynamicSimpleEntity.h"

namespace w_engine {

DynamicSimpleEntity::DynamicSimpleEntity(
    Settings& settings,
    ISimpleTextures& textures,
    const Config& config)
    : DynamicEntity(settings, config),
      _textures(textures) {}

void DynamicSimpleEntity::render(SDL_Renderer& renderer, Camera& camera) const {
    auto& texture = _textures.getTexture(getType());
    const auto textureRect = computeTextureViewportRect(camera);
    renderTexture(renderer, texture, textureRect);

    if (getSettings().showHitboxes()) {
        renderEntityHitbox(renderer, camera);
    }
    if (getSettings().showTextureHitboxes()) {
        renderTextureHitbox(renderer, camera, textureRect);
    }
}

}
