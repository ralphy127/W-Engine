#pragma once

#include <SDL.h>
#include <Utils/f2v.h>
#include "WEngine/Settings.h"

namespace w_engine {

/// @brief Base class representing any object in the world with a position and size.
class Entity : public ISettingsObserver {
public:
    using Type = uint16_t;
    using Id = uint16_t;

    /// @brief Configuration structure used for constructing entities.
    struct Config {
        utils::f2v pos;  ///< Initial position of the entity.
        utils::f2v size; ///< Size of the entity.
        Type type;       ///< Entity type identifier.
    };

    Entity(Settings&, const Config& config);
    virtual ~Entity() { _settings.unregisterObserver(*this); }

    utils::f2v getPos() const { return _pos; }
    void setPos(utils::f2v pos) { _pos = pos; }

    utils::f2v getSize() const { return _size; }
    void setSize(utils::f2v size) { _size = size; }

    utils::f2v getCenter() const { return {_pos.x + _size.x * 0.5f, _pos.y + _size.y * 0.5f}; }

    SDL_FRect getHitbox() const;
    void setHitbox(SDL_Rect hitbox);

    Id getId() const { return _id; }
    
    void onSettingsChanged() override;

protected:
    Type getType() const { return _type; }

    uint32_t getTileSize() const { return _tileSize; }

    const Settings& getSettings() const { return _settings; }

private:
    Settings& _settings;        ///< Reference to shared engine settings.
    uint32_t _tileSize;         ///< Cached tile size.
    utils::f2v _pos;            ///< Current position of the entity.
    utils::f2v _size;           ///< Current size of the entity.
    Type _type;                 ///< Identifier for the type of entity.
    Id _id;                     ///< Unique id of entity.

    static inline Id nextId{0}; ///< Unique id of next created entity
};

}
