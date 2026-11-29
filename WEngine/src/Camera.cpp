#include "WEngine/Camera.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace w_engine {

Camera::Camera(Settings& settings)
    : _settings(settings) {

    _windowSize = _settings.getWindowSize();

    _settings.registerObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Camera created");
}

Camera::~Camera() {
    _settings.unregisterObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "Camera destroyed");
}

SDL_Rect Camera::getViewport() const {
    return {
        0,
        0,
        static_cast<int>(_windowSize.x),
        static_cast<int>(_windowSize.y)
    };
}

SDL_Rect Camera::worldToViewport(const utils::f2v& pos, const utils::f2v& size) const {
    return {
        static_cast<int>(std::round((pos.x - _pos.x) * _zoom)),
        static_cast<int>(std::round((pos.y - _pos.y) * _zoom)),
        static_cast<int>(std::round(size.x * _zoom)),
        static_cast<int>(std::round(size.y * _zoom))
    };
}

SDL_Rect Camera::worldToViewport(const SDL_FRect& worldRect) const {
    return worldToViewport({worldRect.x, worldRect.y}, {worldRect.w, worldRect.h});
}

utils::f2v Camera::viewportToWorld(const utils::i2v& screenPos) const {
    return {
        _pos.x + static_cast<float>(screenPos.x) / _zoom,
        _pos.y + static_cast<float>(screenPos.y) / _zoom
    };
}

void Camera::centerOn(const utils::f2v& target) {
    _pos = {
        target.x - (_windowSize.x / 2.f) / _zoom,
        target.y - (_windowSize.y / 2.f) / _zoom
    };
}

void Camera::smoothCenterOn(const utils::f2v& target, float deltaTime, float speed) {
    const utils::f2v desired{
        target.x - (_windowSize.x / 2.f) / _zoom,
        target.y - (_windowSize.y / 2.f) / _zoom
    };

    const auto t = 1.0f - std::exp(-speed * deltaTime);
    _pos += (desired - _pos) * t;
}

void Camera::clampToBounds(const utils::f2v& worldBounds) {
    const auto viewW = (_windowSize.x / _zoom);
    const auto viewH = (_windowSize.y / _zoom);
    const auto maxX = std::max(0.0f, worldBounds.x - viewW);
    const auto maxY = std::max(0.0f, worldBounds.y - viewH);

    _pos.x = std::clamp(_pos.x, 0.0f, maxX);
    _pos.y = std::clamp(_pos.y, 0.0f, maxY);
}

void Camera::setZoom(float zoom) {
    if (zoom <= 0.0f)
        throw std::invalid_argument("Zoom must be positive");

    _zoom = zoom;
}

}
