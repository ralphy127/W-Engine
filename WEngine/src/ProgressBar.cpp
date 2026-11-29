#include "WEngine/ProgressBar.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <Utils/SDLUtils.h>

namespace w_engine {

namespace {

void fillColoredRect(SDL_Renderer& renderer, const SDL_Rect& rect, SDL_Color color) {
    utils::SDLUtils::setRenderDrawColor(renderer, color);
    SDL_RenderFillRect(&renderer, &rect);
}

} // namespace

ProgressBar::ProgressBar(
    const Config& config,
    RatioProvider ratioProvider,
    ReadyProvider readyProvider)
    : _config(config),
      _ratioProvider(std::move(ratioProvider)),
      _readyProvider(std::move(readyProvider)) {

    setPos(_config.pos);
    if (_ratioProvider) {
        _currentRatio = std::clamp(_ratioProvider(), 0.0f, 1.0f);
        _trailRatio = _currentRatio;
    }
}

void ProgressBar::update(float deltaTime) {
    if (!_ratioProvider) {
        return;
    }

    _currentRatio = std::clamp(_ratioProvider(), 0.0f, 1.0f);

    if (_config.showTrail) {
        if (_trailRatio > _currentRatio) {
            _trailRatio = std::max(_currentRatio, _trailRatio - _config.trailSpeed * deltaTime);
        } else {
            _trailRatio = _currentRatio;
        }
    } else {
        _trailRatio = _currentRatio;
    }
}

void ProgressBar::render(SDL_Renderer& renderer, Camera& /*camera*/) {
    if (!isVisible()) {
        return;
    }

    const auto pos = getPos();
    const auto x = static_cast<int>(std::round(pos.x));
    const auto y = static_cast<int>(std::round(pos.y));
    const auto w = static_cast<int>(std::round(_config.size.x));
    const auto h = static_cast<int>(std::round(_config.size.y));
    const auto pad = _config.borderPadding;
    const auto innerW = std::max(0, w - 2 * pad);
    const auto innerH = std::max(0, h - 2 * pad);

    // 1. Background
    const SDL_Rect bgRect{x, y, w, h};
    fillColoredRect(renderer, bgRect, _config.backgroundColor);

    // 2. Smooth damage/consumption trail
    if (_config.showTrail && _trailRatio > _currentRatio) {
        const SDL_Rect trailRect{
            x + pad,
            y + pad,
            static_cast<int>(std::round(innerW * _trailRatio)),
            innerH
        };
        fillColoredRect(renderer, trailRect, _config.trailColor);
    }

    // 3. Active fill bar
    const auto isReady = !_readyProvider || _readyProvider();
    const auto activeColor = isReady ? _config.fillColor : _config.inactiveFillColor;
    const SDL_Rect fillRect{
        x + pad,
        y + pad,
        static_cast<int>(std::round(innerW * _currentRatio)),
        innerH
    };
    fillColoredRect(renderer, fillRect, activeColor);

    // 4. Optional threshold tick mark
    if (_config.thresholdRatio.has_value()) {
        const auto tr = std::clamp(*_config.thresholdRatio, 0.0f, 1.0f);
        const auto lineX = x + pad + static_cast<int>(std::round(innerW * tr));
        utils::SDLUtils::setRenderDrawColor(renderer, _config.thresholdColor);
        SDL_RenderDrawLine(&renderer, lineX, y, lineX, y + h - 1);
    }

    // 5. Border or custom frame texture
    if (_config.frameTexture) {
        if (SDL_RenderCopy(&renderer, _config.frameTexture, nullptr, &bgRect) < 0) {
            throw std::runtime_error(
                std::string("SDL_RenderCopy error in ProgressBar: ") + SDL_GetError());
        }
    } else {
        utils::SDLUtils::setRenderDrawColor(renderer, _config.borderColor);
        SDL_RenderDrawRect(&renderer, &bgRect);
    }
}

} // namespace w_engine
