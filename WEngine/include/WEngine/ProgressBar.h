#pragma once

#include <SDL.h>
#include <functional>
#include <optional>
#include "WEngine/HUDElement.h"
#include "WEngine/IScalable.h"

namespace w_engine {

/// @brief Universal, data-driven HUD progress bar widget (HP, Mana, Momentum, Stamina, Boss).
/// Decoupled from specific game entities via a normalized value callback.
class ProgressBar : public HUDElement, public IScalable {
public:
    /// @brief Callback returning current fill ratio in [0.0f, 1.0f].
    using RatioProvider = std::function<float()>;

    /// @brief Optional callback returning whether the bar is in its "active/ready" color state.
    using ReadyProvider = std::function<bool()>;

    struct Config {
        utils::f2v pos{24.0f, 22.0f};
        utils::f2v size{200.0f, 16.0f};
        int borderPadding{2};

        SDL_Color backgroundColor{20, 22, 30, 220};
        SDL_Color borderColor{90, 98, 120, 255};
        SDL_Color fillColor{200, 45, 65, 255};
        SDL_Color inactiveFillColor{55, 115, 145, 255};

        bool showTrail{false};                  ///< Enables smooth trailing bar on drop
        SDL_Color trailColor{120, 30, 45, 255}; ///< Color of the trailing bar
        float trailSpeed{0.45f};                ///< Decay speed of trail (ratio/s)

        std::optional<float> thresholdRatio{};  ///< Optional vertical marker in [0, 1]
        SDL_Color thresholdColor{230, 240, 255, 210};

        SDL_Texture* frameTexture{nullptr};     ///< Optional texture over bar frame
    };

    ProgressBar(
        const Config& config,
        RatioProvider ratioProvider,
        ReadyProvider readyProvider = nullptr);

    void update(float deltaTime) override;
    void render(SDL_Renderer& renderer, Camera& camera) override;

    void applyScale(float scale) override { _config.size *= scale; }
    void setSize(utils::f2v size) { _config.size = size; }

private:
    Config _config;
    RatioProvider _ratioProvider;
    ReadyProvider _readyProvider;
    float _currentRatio{1.0f};
    float _trailRatio{1.0f};
};

} // namespace w_engine
