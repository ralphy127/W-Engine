#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <variant>
#include <vector>
#include <Utils/Logging.h>
#include <Utils/f2v.h>
#include "WEngine/Entity.h"
#include "WEngine/Settings.h"
#include "WEngine/TileLayer.h"

namespace w_engine {

/// @brief Supported property value types in JSON configuration files.
using PropertyValue = std::variant<float, int, bool, std::string>;

/// @brief Numeric identifier for named player spawn points within a room.
using SpawnPointId = uint16_t;

/// @brief Callback mapping a human-readable entity type string from JSON to a numeric Entity::Type.
using EntityTypeResolver = std::function<Entity::Type(const std::string&)>;

/// @brief Computes a deterministic non-zero 16-bit FNV-1a hash for string identifiers in JSON.
/// Returns 0 for an empty string.
constexpr uint16_t hashStringId(std::string_view str) noexcept {
    if (str.empty()) {
        return 0;
    }
    uint32_t hash{2166136261u};
    for (const auto c : str) {
        hash ^= static_cast<uint8_t>(c);
        hash *= 16777619u;
    }
    const auto folded = static_cast<uint16_t>((hash >> 16) ^ (hash & 0xFFFFu));
    return folded == 0 ? 1 : folded;
}

/// @brief Default player spawn point identifier (corresponds to "default" in entities.json).
constexpr SpawnPointId defaultSpawnPointId = hashStringId("default");

/// @brief Universal descriptor for an entity (enemy, NPC, item, boss) loaded from entities.json.
struct EntitySpawnData {
    Entity::Id id{};     ///< Unique instance ID within the world (0 = none; used by WorldState)
    Entity::Type type{}; ///< Numeric entity archetype / category ID (mapped from JSON "type")
    utils::f2v pos{};    ///< Exact X, Y spawn coordinates in pixels
    std::unordered_map<std::string, PropertyValue> properties{};

    template <typename T>
    T getPropertyOr(const std::string& key, const T& defaultVal) const {
        const auto it = properties.find(key);
        if (it == properties.end()) {
            return defaultVal;
        }
        if (std::holds_alternative<T>(it->second)) {
            return std::get<T>(it->second);
        }
        // Safe numeric conversion between int and float values parsed from JSON
        if constexpr (std::is_same_v<T, float>) {
            if (std::holds_alternative<int>(it->second)) {
                return static_cast<float>(std::get<int>(it->second));
            }
        } else if constexpr (std::is_same_v<T, int>) {
            if (std::holds_alternative<float>(it->second)) {
                return static_cast<int>(std::round(std::get<float>(it->second)));
            }
        }
        return defaultVal;
    }
};

/// @brief Descriptor for a room transition trigger (door / shaft).
struct DoorData {
    utils::f2v pos{};                              ///< Top-left trigger corner in pixels
    utils::f2v size{};                             ///< Width and height of trigger in pixels
    LevelId targetLevel{};                         ///< Destination level ID (0 -> level_000)
    SpawnPointId targetSpawn{defaultSpawnPointId}; ///< Target spawn ID in destination room

    SDL_FRect getHitbox() const { return {pos.x, pos.y, size.x, size.y}; }
};

/// @brief Render depth layer for free-placed decorative props.
/// Order: Parallax -> BackFar -> BackNear -> TileLayer+Characters -> Lighting -> Front -> HUD.
enum class PropLayer : uint8_t {
    BackFar = 0,
    BackNear = 1,
    Front = 2
};

/// @brief Free-placed decorative prop descriptor loaded from a room's entities.json "props" array.
struct PropData {
    std::string propId{};
    std::string atlas{"LowerLayerProps"};
    utils::f2v pos{};
    PropLayer layer{PropLayer::BackNear};
    float scale{1.0f};
    float rotation{0.0f};
    bool flipX{false};
    float parallax{1.0f};
    float brightness{1.0f};
    bool sway{false};
    bool lightCone{false};
};

/// @brief Complete spatial and entity configuration data for a room loaded from JSON.
struct LevelEntitiesData {
    utils::f2v cameraBounds{};                                   ///< Room size in px for clamping
    std::unordered_map<SpawnPointId, utils::f2v> playerSpawns{}; ///< Entry spawns by SpawnPointId
    std::vector<DoorData> doors{};                               ///< Room transition triggers
    std::vector<EntitySpawnData> entities{};                     ///< Enemies, NPCs, collectibles
    std::vector<PropData> props{};                               ///< Decorative props

    utils::f2v getSpawnPosition(SpawnPointId spawnId) const;
};

/// @brief Represents a single room / level composed of a dynamic list of layers and entity data.
class Level {
public:
    Level(
        IMapTextures&,
        const ITileClassifier&,
        Settings&,
        SDL_Renderer&,
        LevelId,
        EntityTypeResolver typeResolver = {});
    ~Level() { SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "Level %hu destroyed", _id); }

    /// @brief Renders all layers of the level from background to foreground.
    void render(SDL_Renderer&, Camera&) const;

    /// @brief Renders only parallax background layers (before BackFar / BackNear decorative props).
    void renderBackground(SDL_Renderer&, Camera&) const;

    /// @brief Renders only the primary collision tile map layer (after BackFar/BackNear props).
    void renderMap(SDL_Renderer&, Camera&) const;

    /// @brief Renders optional parallax foreground layer (after Front props, before HUD).
    void renderForeground(SDL_Renderer&, Camera&) const;

    const TileLayer::Grid& getMapView() const;
    const LevelEntitiesData& getEntitiesData() const { return _entitiesData; }
    LevelId getId() const { return _id; }

private:
    std::string getEntitiesJsonPath() const;
    void loadEntitiesFromJson(const Settings& settings, const EntityTypeResolver& typeResolver);

    LevelId _id;
    std::vector<std::unique_ptr<ILayer>> _layers{}; ///< Dynamic list of room layers
    std::unique_ptr<ILayer> _foregroundLayer{};     ///< Optional parallax foreground layer
    TileLayer* _mapLayer{nullptr};                  ///< Non-owning pointer to map tile layer
    LevelEntitiesData _entitiesData{};              ///< Spawns, doors, and entities from JSON
};

} // namespace w_engine
