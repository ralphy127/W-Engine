#pragma once

#include <SDL.h>
#include <Utils/Logging.h>
#include <Utils/f2v.h>
#include <Utils/i2v.h>
#include "WEngine/Settings.h"

namespace w_engine {

class Camera : public ISettingsObserver {
public:
    Camera(Settings&);
    ~Camera();
    
    SDL_Rect getViewport() const;

    /// @brief Applies camera transformations to a given position and size.
    SDL_Rect worldToViewport(const utils::f2v& pos, const utils::f2v& size) const;

    /// @brief Applies camera transformations to an SDL_FRect in world space.
    SDL_Rect worldToViewport(const SDL_FRect& worldRect) const;

    /// @brief Converts a viewport (screen pixel) point into world coordinates.
    utils::f2v viewportToWorld(const utils::i2v& screenPos) const;

    void centerOn(const utils::f2v& target);

    /// @brief Smoothly interpolates camera position toward target using exponential damping.
    void smoothCenterOn(const utils::f2v& target, float deltaTime, float speed = 7.5f);

    /// @brief Restricts camera top-left position within [0, worldBounds - viewport].
    void clampToBounds(const utils::f2v& worldBounds);

    utils::f2v getPos() const { return _pos; }
    void setPos(const utils::f2v& pos) { _pos = pos; }
    void move(const utils::f2v& delta) { _pos += delta; }

    float getZoom() const { return _zoom; }
    void setZoom(float zoom);

    void setWindowSize(const utils::i2v& windowSize) { _windowSize = windowSize; }

    void onSettingsChanged() override { setWindowSize(_settings.getWindowSize()); }

private:
    Settings& _settings;       ///< Reference to global settings.

    utils::f2v _pos{};         ///< Current top-left position of the camera in world space.
    utils::i2v _windowSize{};  ///< Size of the viewport window in pixels.
    float _zoom{1.0f};         ///< Zoom factor applied to camera projection.
};

}
