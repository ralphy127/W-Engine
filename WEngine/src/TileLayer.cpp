#include "WEngine/TileLayer.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace w_engine {

namespace {

constexpr std::string_view tileLayerTypeToName(TileLayer::Type type) noexcept {
    switch (type) {
        case TileLayer::Type::FRONT_DECORATION: return "front_decoration";
        case TileLayer::Type::MAP:              return "map";
        case TileLayer::Type::BACK_DECORATION:  return "back_decoration";
    }
    return {};
}

} // namespace

TileLayer::TileLayer(
    IMapTextures& mapTextures,
    const ITileClassifier& tileClassifier,
    Settings& settings,
    Type type,
    LevelId level) 
    : _mapTextures(mapTextures),
      _tileClassifier(tileClassifier),
      _settings(settings),
      _type(type),
      _levelId(level) {

    _tileSize = _settings.getTileSize();
    const auto path = getCSVPath();
    loadFromCSV(path);

    _settings.registerObserver(*this);
}

void TileLayer::render(SDL_Renderer& renderer, Camera& camera) const {
    const auto rows = _grid.size();
    const auto viewPort = camera.getViewport();
    const utils::f2v size(static_cast<float>(_tileSize), static_cast<float>(_tileSize));

    for (size_t row = 0; row < rows; ++row) {
        const auto cols = _grid[row].size();
        for (size_t col = 0; col < cols; ++col) {
            const auto tileId = _grid[row][col];

            const auto [tileType, textureIndex] = _tileClassifier.classify(tileId);
            if (textureIndex == -1)
                continue;

            auto& tileTexture = _mapTextures.getTexture(tileType, textureIndex);

            const utils::f2v pos(
                static_cast<float>(col * _tileSize),
                static_cast<float>(row * _tileSize));
            const auto tileRect = camera.worldToViewport(pos, size);

            if (!SDL_HasIntersection(&tileRect, &viewPort))
                continue;

            SDL_RenderCopy(&renderer, &tileTexture, nullptr, &tileRect);
        }
    }
}

const TileLayer::Grid& TileLayer::getGridView() const {
    return _grid;
}

std::string TileLayer::getCSVPath() const {
    const auto fileName = tileLayerTypeToName(_type);
    if (fileName.empty()) {
        throw std::runtime_error("failed to get csv path: wrong map type.");
    }
    return buildLevelPath(_levelId, std::string(fileName) + ".csv");
}

void TileLayer::loadFromCSV(const std::string& path) {
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("failed to open tile map: " + path);

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string tileId;
        std::vector<int> row;

        while (std::getline(ss, tileId, ','))
            row.push_back(std::stoi(tileId));

        _grid.push_back(std::move(row));
    }
}

}
