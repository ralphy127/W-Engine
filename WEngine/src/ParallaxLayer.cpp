#include "WEngine/ParallaxLayer.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>

namespace w_engine {

namespace {

constexpr std::string_view parallaxTypeToName(ParallaxLayer::Type type) noexcept {
    switch (type) {
        case ParallaxLayer::Type::NEAR:       return "near";
        case ParallaxLayer::Type::FAR:        return "far";
        case ParallaxLayer::Type::BACKGROUND: return "background";
        case ParallaxLayer::Type::FOREGROUND: return "foreground";
    }
    return {};
}

} // namespace

ParallaxLayer::ParallaxLayer(
    Settings& settings,
    SDL_Renderer& renderer,
    Type type,
    LevelId levelId,
    float parallaxSpeed)
    : _settings(settings),
      _type(type),
      _levelId(levelId),
      _parallaxSpeed(parallaxSpeed) {

    _settings.registerObserver(*this);

    _tileSize = _settings.getTileSize();

    try {
        const auto path = getTexturePath();
        _texture = TexturesManager::loadFromFile(renderer, path);
        SDL_SetTextureBlendMode(_texture.get(), SDL_BLENDMODE_BLEND);
        SDL_QueryTexture(_texture.get(), nullptr, nullptr, &_texWidth, &_texHeight);
    }
    catch (const std::exception& e) {
        throw std::runtime_error(std::string("Failed to initialize parallax texture of levelId") +
            std::to_string(_levelId) + ", error: " + e.what());
    }
}

std::string ParallaxLayer::buildTexturePath(Type type, LevelId levelId) {
    const auto fileName = parallaxTypeToName(type);
    if (fileName.empty()) {
        throw std::runtime_error("failed to get texture: wrong type");
    }
    return buildLevelPath(levelId, "textures/" + std::string(fileName) + ".png");
}

std::string ParallaxLayer::getTexturePath() const {
    return buildTexturePath(_type, _levelId);
}

void ParallaxLayer::render(SDL_Renderer& renderer, Camera& camera) const {
    const SDL_Rect vp = camera.getViewport();
    if (_texWidth <= 0 || _texHeight <= 0 || vp.w <= 0 || vp.h <= 0) {
        return;
    }

    // Legacy tiny solid placeholders (e.g. 64x64) or static 0-speed backdrops fill screen directly
    if (_parallaxSpeed <= 0.0f || (_texWidth <= 64 && _texHeight <= 64)) {
        if (SDL_RenderCopy(&renderer, _texture.get(), nullptr, nullptr) < 0) {
            throw std::runtime_error(
                std::string("Failed to render parallax texture of levelId: ") +
                std::to_string(_levelId));
        }
        return;
    }

    // Foreground atmospheric layer renders at exact viewport height with no Y-parallax.
    // Background layers use 18% vertical overscan for subtle clamped Y-parallax.
    const bool isForeground = (_type == Type::FOREGROUND);
    const int drawH = isForeground
        ? vp.h
        : std::max(vp.h, static_cast<int>(std::ceil(static_cast<float>(vp.h) * 1.18f)));
    const float aspect = static_cast<float>(_texWidth) / static_cast<float>(_texHeight);
    const int drawW = std::max(1, static_cast<int>(std::round(static_cast<float>(drawH) * aspect)));

    const float zoom = camera.getZoom();
    const float scrollX = camera.getPos().x * zoom * _parallaxSpeed;
    float offsetX = std::fmod(scrollX, static_cast<float>(drawW));
    if (offsetX < 0.0f) {
        offsetX += static_cast<float>(drawW);
    }
    const int startX = -static_cast<int>(std::floor(offsetX));

    const int maxSlackY = drawH - vp.h;
    int drawY = 0;
    if (!isForeground && maxSlackY > 0) {
        const float scrollY = camera.getPos().y * zoom * (_parallaxSpeed * 0.28f);
        const float clampedY = std::clamp(scrollY, 0.0f, static_cast<float>(maxSlackY));
        drawY = -static_cast<int>(std::round(clampedY));
    }

    for (int x = startX; x < vp.w; x += drawW) {
        const SDL_Rect dst{x, drawY, drawW, drawH};
        if (SDL_RenderCopy(&renderer, _texture.get(), nullptr, &dst) < 0) {
            throw std::runtime_error(
                std::string("Failed to render parallax texture of levelId: ") +
                std::to_string(_levelId));
        }
    }
}

void ParallaxLayer::onSettingsChanged() {
    _tileSize = _settings.getTileSize();
}

}