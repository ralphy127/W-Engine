#include "WEngine/Level.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <Utils/Json.h>
#include "WEngine/ParallaxLayer.h"

namespace w_engine {

namespace {

constexpr utils::f2v kDefaultSpawnPos{128.0f, 544.0f};
constexpr utils::f2v kDefaultDoorSize{40.0f, 128.0f};
constexpr float kBackgroundParallax = 0.06f;
constexpr float kFarParallax = 0.20f;
constexpr float kNearParallax = 0.45f;
constexpr float kForegroundParallax = 1.18f;

std::unique_ptr<ILayer> tryCreateParallaxLayer(
    Settings& settings,
    SDL_Renderer& renderer,
    ParallaxLayer::Type type,
    LevelId id,
    float speed) {

    if (!std::filesystem::exists(ParallaxLayer::buildTexturePath(type, id))) {
        return nullptr;
    }
    return std::make_unique<ParallaxLayer>(settings, renderer, type, id, speed);
}

utils::f2v computeDefaultCameraBounds(const TileLayer::Grid& grid, uint32_t tileSize) {
    const auto ts = static_cast<float>(tileSize);
    const auto rows = static_cast<float>(grid.size());
    std::size_t maxCols = 0;
    for (const auto& row : grid) {
        maxCols = std::max(maxCols, row.size());
    }
    return {static_cast<float>(maxCols) * ts, rows * ts};
}

void parseCameraBounds(const utils::JsonValue& root, utils::f2v& bounds) {
    if (!root.contains("camera_bounds")) {
        return;
    }
    const auto& cb = root["camera_bounds"];
    if (!cb["override"].asBool(false)) {
        return;
    }
    bounds = {cb["width"].asFloat(bounds.x), cb["height"].asFloat(bounds.y)};
}

utils::f2v parseSpawnCoords(const utils::JsonValue& node) {
    return {
        node["x"].asFloat(kDefaultSpawnPos.x),
        node["y"].asFloat(kDefaultSpawnPos.y)
    };
}

void parseSpawns(const utils::JsonValue& root, LevelEntitiesData& out) {
    if (root.contains("player_start")) {
        out.playerSpawns[defaultSpawnPointId] = parseSpawnCoords(root["player_start"]);
    }
    if (!root.contains("spawns")) {
        return;
    }
    for (const auto& [spawnName, spawnNode] : root["spawns"].asObject()) {
        out.playerSpawns[hashStringId(spawnName)] = parseSpawnCoords(spawnNode);
    }
}

void parseDoors(const utils::JsonValue& root, std::vector<DoorData>& outDoors) {
    if (!root.contains("doors")) {
        return;
    }
    const auto& doorsArr = root["doors"].asArray();
    outDoors.reserve(doorsArr.size());

    for (const auto& doorNode : doorsArr) {
        DoorData door{};
        door.pos = {doorNode["x"].asFloat(0.0f), doorNode["y"].asFloat(0.0f)};
        door.size = {
            doorNode["width"].asFloat(kDefaultDoorSize.x),
            doorNode["height"].asFloat(kDefaultDoorSize.y)
        };
        door.targetLevel = static_cast<LevelId>(doorNode["target_level"].asInt(0));
        const auto targetSpawnName = doorNode["target_spawn"].asStringOr("default");
        door.targetSpawn = hashStringId(targetSpawnName);
        outDoors.push_back(std::move(door));
    }
}

std::optional<PropertyValue> toPropertyValue(const utils::JsonValue& propVal) {
    if (propVal.isBool()) {
        return propVal.asBool();
    }
    if (propVal.isString()) {
        return propVal.asString();
    }
    if (!propVal.isNumber()) {
        return std::nullopt;
    }
    const auto d = propVal.asDouble();
    if (std::floor(d) == d) {
        return static_cast<int>(d);
    }
    return static_cast<float>(d);
}

Entity::Id parseEntityId(const utils::JsonValue& entNode) {
    if (!entNode.contains("id")) {
        return 0;
    }
    if (entNode["id"].isNumber()) {
        return static_cast<Entity::Id>(entNode["id"].asInt(0));
    }
    return hashStringId(entNode["id"].asStringOr(""));
}

Entity::Type parseEntityType(
    const utils::JsonValue& entNode,
    const EntityTypeResolver& typeResolver) {

    if (entNode.contains("type") && entNode["type"].isNumber()) {
        return static_cast<Entity::Type>(entNode["type"].asInt(0));
    }
    const auto typeStr = entNode["type"].asStringOr("corrupted_guard");
    return typeResolver ? typeResolver(typeStr) : hashStringId(typeStr);
}

EntitySpawnData parseSingleEntity(
    const utils::JsonValue& entNode,
    const EntityTypeResolver& typeResolver) {

    EntitySpawnData data{};
    data.id = parseEntityId(entNode);
    data.type = parseEntityType(entNode, typeResolver);
    data.pos = {entNode["x"].asFloat(0.0f), entNode["y"].asFloat(0.0f)};

    if (entNode.contains("direction") && entNode["direction"].isString()) {
        data.properties["direction"] = entNode["direction"].asString();
    }
    if (!entNode.contains("properties")) {
        return data;
    }
    for (const auto& [propKey, propVal] : entNode["properties"].asObject()) {
        if (auto parsed = toPropertyValue(propVal)) {
            data.properties[propKey] = std::move(*parsed);
        }
    }
    return data;
}

void parseEntities(
    const utils::JsonValue& root,
    const EntityTypeResolver& typeResolver,
    std::vector<EntitySpawnData>& outEntities) {

    const std::string entitiesKey = root.contains("entities") ? "entities" : "enemies";
    if (!root.contains(entitiesKey)) {
        return;
    }
    const auto& entArr = root[entitiesKey].asArray();
    outEntities.reserve(entArr.size());

    for (const auto& entNode : entArr) {
        outEntities.push_back(parseSingleEntity(entNode, typeResolver));
    }
}

PropLayer parsePropLayer(const std::string& layerStr) {
    if (layerStr == "back_far") {
        return PropLayer::BackFar;
    }
    if (layerStr == "front") {
        return PropLayer::Front;
    }
    return PropLayer::BackNear;
}

void parseProps(const utils::JsonValue& root, std::vector<PropData>& outProps) {
    if (!root.contains("props") || !root["props"].isArray()) {
        return;
    }
    const auto& propsArr = root["props"].asArray();
    outProps.reserve(propsArr.size());

    for (const auto& propNode : propsArr) {
        if (!propNode.isObject()) {
            continue;
        }
        PropData prop{};
        prop.propId = propNode["prop_id"].asStringOr("ruined_pillar");
        prop.atlas = propNode["atlas"].asStringOr("LowerLayerProps");
        prop.pos = {propNode["x"].asFloat(0.0f), propNode["y"].asFloat(0.0f)};
        prop.layer = parsePropLayer(propNode["layer"].asStringOr("back_near"));
        prop.scale = std::clamp(propNode["scale"].asFloat(1.0f), 0.1f, 8.0f);
        prop.rotation = propNode["rotation"].asFloat(0.0f);
        prop.flipX = propNode["flip_x"].asBool(false);
        prop.parallax = std::clamp(propNode["parallax"].asFloat(1.0f), 0.1f, 2.5f);
        prop.brightness = std::clamp(propNode["brightness"].asFloat(1.0f), 0.05f, 1.0f);
        prop.sway = propNode["sway"].asBool(false);
        prop.lightCone = propNode["light_cone"].asBool(false);
        outProps.push_back(std::move(prop));
    }
}

} // namespace

utils::f2v LevelEntitiesData::getSpawnPosition(SpawnPointId spawnId) const {
    if (const auto it = playerSpawns.find(spawnId); it != playerSpawns.end()) {
        return it->second;
    }
    if (const auto defIt = playerSpawns.find(defaultSpawnPointId); defIt != playerSpawns.end()) {
        return defIt->second;
    }
    if (!playerSpawns.empty()) {
        return playerSpawns.begin()->second;
    }
    return kDefaultSpawnPos;
}

Level::Level(
    IMapTextures& mapTextures,
    const ITileClassifier& tileClassifier,
    Settings& settings,
    SDL_Renderer& renderer,
    LevelId id,
    EntityTypeResolver typeResolver)
    : _id(id) {

    try {
        _layers.push_back(std::make_unique<ParallaxLayer>(
            settings, renderer, ParallaxLayer::Type::BACKGROUND, _id, kBackgroundParallax));
        _layers.push_back(std::make_unique<ParallaxLayer>(
            settings, renderer, ParallaxLayer::Type::FAR, _id, kFarParallax));

        if (auto nearLayer = tryCreateParallaxLayer(
                settings, renderer, ParallaxLayer::Type::NEAR, _id, kNearParallax)) {
            _layers.push_back(std::move(nearLayer));
        }

        auto mapTileLayer = std::make_unique<TileLayer>(
            mapTextures, tileClassifier, settings, TileLayer::Type::MAP, _id);
        _mapLayer = mapTileLayer.get();
        _layers.push_back(std::move(mapTileLayer));

        _foregroundLayer = tryCreateParallaxLayer(
            settings, renderer, ParallaxLayer::Type::FOREGROUND, _id, kForegroundParallax);

        loadEntitiesFromJson(settings, typeResolver);

        SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Level %hu created", _id);
    } catch (const std::runtime_error& e) {
        throw std::runtime_error(
            "Loading level " + std::to_string(_id) + " error: " + e.what());
    }
}

void Level::render(SDL_Renderer& renderer, Camera& camera) const {
    for (const auto& layer : _layers) {
        if (layer) {
            layer->render(renderer, camera);
        }
    }
    if (_foregroundLayer) {
        _foregroundLayer->render(renderer, camera);
    }
}

void Level::renderBackground(SDL_Renderer& renderer, Camera& camera) const {
    for (const auto& layer : _layers) {
        if (layer && layer.get() != _mapLayer) {
            layer->render(renderer, camera);
        }
    }
}

void Level::renderMap(SDL_Renderer& renderer, Camera& camera) const {
    if (_mapLayer) {
        _mapLayer->render(renderer, camera);
    }
}

void Level::renderForeground(SDL_Renderer& renderer, Camera& camera) const {
    if (_foregroundLayer) {
        _foregroundLayer->render(renderer, camera);
    }
}

const TileLayer::Grid& Level::getMapView() const {
    if (_mapLayer) {
        return _mapLayer->getGridView();
    }
    throw std::runtime_error("Level " + std::to_string(_id) + " map not initialized");
}

std::string Level::getEntitiesJsonPath() const {
    return buildLevelPath(_id, "entities.json");
}

void Level::loadEntitiesFromJson(
    const Settings& settings,
    const EntityTypeResolver& typeResolver) {

    _entitiesData.cameraBounds = computeDefaultCameraBounds(getMapView(), settings.getTileSize());

    const auto path = getEntitiesJsonPath();
    if (!std::filesystem::exists(path)) {
        SDL_LogDebug(
            utils::LOG_CATEGORY_SETUP,
            "No entities.json found for level %hu (%s), using defaults",
            _id,
            path.c_str());
        return;
    }

    const auto root = utils::JsonValue::parseFile(path);
    parseCameraBounds(root, _entitiesData.cameraBounds);
    parseSpawns(root, _entitiesData);
    parseDoors(root, _entitiesData.doors);
    parseEntities(root, typeResolver, _entitiesData.entities);
    parseProps(root, _entitiesData.props);

    SDL_LogInfo(
        utils::LOG_CATEGORY_SETUP,
        "Loaded level_%03hu: %zu spawns, %zu doors, %zu entities, %zu props",
        _id,
        _entitiesData.playerSpawns.size(),
        _entitiesData.doors.size(),
        _entitiesData.entities.size(),
        _entitiesData.props.size());
}

} // namespace w_engine
