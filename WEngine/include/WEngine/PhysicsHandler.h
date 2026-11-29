#pragma once

#include "WEngine/TileLayer.h"
#include "WEngine/Settings.h"
#include "WEngine/DynamicEntity.h"

namespace w_engine {

/// @brief Contains collision detection and raycast result data.
struct collisionHit {
    utils::f2v point{};   ///< Contact point of collision / ray hit.
    utils::f2v normal{};  ///< Surface normal at collision point.
    float distance{};     ///< Distance from ray origin to hit point.
};

class PhysicsHandler : public ISettingsObserver {
public:
    PhysicsHandler(Settings&);
    ~PhysicsHandler();

    /// @brief Applies gravity force to entity based on ground state and delta time.
    void applyGravity(DynamicEntity&, float deltaTime) const;

    void setGAcceleration(float g) { _gAcceleration = g; }

    /// @brief Handles collisions between entity and map tiles.
    void handleMapCollisions(DynamicEntity&, const TileLayer::Grid&, float deltaTime) const;

    /// @brief Handles attack collisions between player and an entity.
    void handleAttacksCollisions(DynamicEntity& player, DynamicEntity& entity) const;

    /// @brief Casts a 2D ray against non-empty tiles in the map grid.
    /// @param origin      Starting point of the ray in world space.
    /// @param direction   Normalized direction vector of the ray.
    /// @param maxDistance Maximum length of the ray in pixels.
    /// @param map         Tile grid where != -1 represents solid geometry.
    /// @param outHit      Optional output with hit point and distance.
    /// @return True if the ray hits a solid tile within maxDistance.
    bool raycast(
        const utils::f2v& origin,
        const utils::f2v& direction,
        float maxDistance,
        const TileLayer::Grid& map,
        collisionHit* outHit = nullptr) const;

    /// @brief Checks if a point in world coordinates lies inside a solid tile.
    bool isSolidAtWorldPos(const utils::f2v& worldPos, const TileLayer::Grid& map) const;

    void setFallGMultiplier(float fallGMultiplier) { _fallGMultiplier = fallGMultiplier; }

    void onSettingsChanged() override;

private:
    /// @brief Performs AABB collision detection with movement prediction.
    bool AABBcast(
        const SDL_Rect& source,
        const SDL_Rect& target,
        const utils::f2v& velocity,
        collisionHit& outhit,
        float deltaTime) const;

    /// @brief Resolves any pre-existing overlap between hitbox and solid map tiles.
    void resolveInitialOverlaps(
        const TileLayer::Grid& map,
        SDL_FRect& hitbox,
        utils::f2v& velocity,
        bool& landed) const;

    /// @brief Continuous 2D swept AABB collision resolution with sliding against solid tiles.
    void sweepMapCollisions(
        const TileLayer::Grid& map,
        float deltaTime,
        const SDL_FRect& startHitbox,
        utils::f2v& velocity,
        utils::f2v& outFinalPos,
        bool& collidedX,
        bool& collidedY,
        bool& landed) const;

    /// @brief Checks if entity should remain on ground or start falling.
    void checkIfStillOnGround(
        DynamicEntity& entity,
        const TileLayer::Grid& map,
        const SDL_FRect& finalHitbox,
        const utils::f2v& velocity) const;

    /// @brief Probes left and right hitbox sides to update wall-contact flags on entity.
    void checkWallContacts(
        DynamicEntity& entity,
        const TileLayer::Grid& map,
        const SDL_FRect& finalHitbox) const;

    Settings& _settings;          ///< Reference to game settings.

    uint32_t _tileSize{};         ///< Size of map tiles in pixels.
    float _gAcceleration{};       ///< Gravitational acceleration value.
    float _fallGMultiplier{1.0f}; ///< Multiplier for faster falling.
};

}
