#include "WEngine/Drawable.h"

#include <stdexcept>
#include <string>

namespace w_engine {

Drawable::Drawable(Settings& settings, const Config& config)
    : Entity(settings, config),
      _textureSize(config.textureSize),
      _direction(config.direction) {}

int8_t Drawable::directionSign(Direction direction) noexcept {
    switch (direction) {
        case Direction::Left:  return -1;
        case Direction::Right: return 1;
        case Direction::None:  return 0;
    }
    return 0;
}

int8_t Drawable::getDirectionMultiplicator() const {
    return directionSign(_direction);
}

void Drawable::turn() {
    if (_direction == Direction::None)
        return;
    _direction = _direction == Direction::Left ? Direction::Right : Direction::Left;
}

void Drawable::onSettingsChanged() {
    const auto oldTileSize = getTileSize();

    Entity::onSettingsChanged();

    const auto newTileSize = getTileSize();

    if (oldTileSize != 0 && newTileSize != 0 && oldTileSize != newTileSize)
        _textureSize *= (static_cast<float>(newTileSize) / oldTileSize);
}

SDL_Rect Drawable::computeTextureViewportRect(const Camera& camera) const {
    const auto pos = getPos();
    const auto size = getSize();
    const utils::f2v texturePos(
        pos.x - (_textureSize.x - size.x) / 2.f,
        pos.y - (_textureSize.y - size.y));
    return camera.worldToViewport(texturePos, _textureSize);
}

void Drawable::renderTexture(
    SDL_Renderer& renderer,
    SDL_Texture& texture,
    const SDL_Rect& dst) const {

    const auto flip = _direction == Direction::Right ? SDL_FLIP_NONE : SDL_FLIP_HORIZONTAL;
    if (SDL_RenderCopyEx(&renderer, &texture, nullptr, &dst, 0.0, nullptr, flip) < 0) {
        throw std::runtime_error(
            std::string("SDL_RenderCopyEx error: ") + SDL_GetError() +
            " while rendering entity of type: " + std::to_string(getType()));
    }
}

}
