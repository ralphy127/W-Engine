#include "WEngine/Entity.h"

namespace w_engine {

Entity::Entity(Settings& settings, const Config& config) 
    : _settings(settings),
      _pos(config.pos),
      _size(config.size),
      _type(config.type),
      _id{nextId++} {

    _settings.registerObserver(*this);
    _tileSize = _settings.getTileSize();
}

SDL_FRect Entity::getHitbox() const {
    return {
        _pos.x,
        _pos.y,
        _size.x,
        _size.y
    };
}

void Entity::setHitbox(SDL_Rect hitbox) {
    _pos = utils::f2v(static_cast<float>(hitbox.x), static_cast<float>(hitbox.y));
    _size = utils::f2v(static_cast<float>(hitbox.w), static_cast<float>(hitbox.h));
}

void Entity::onSettingsChanged() {
    const auto oldTileSize = _tileSize;
    _tileSize = _settings.getTileSize();

    if (oldTileSize != 0 && _tileSize != 0 && oldTileSize != _tileSize)
        _size *= (static_cast<float>(_tileSize) / oldTileSize);
}

}
