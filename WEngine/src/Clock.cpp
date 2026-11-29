#include "WEngine/Clock.h"

#include <thread>

namespace w_engine {

Clock::Clock(Settings& settings) 
    : _settings(settings)
{   
    onSettingsChanged();

    _settings.registerObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Clock created");
}

void Clock::tickAndWait() {
    using namespace std::chrono;

    _now = Type::now();
    const auto frameDuration = _now - _lastFrameTime;

    if (frameDuration < _targetFrameDuration) {
        const auto sleepTime = _targetFrameDuration - frameDuration;

        constexpr auto activeWait = 0.9f;
        const auto safeSleepTime = duration_cast<milliseconds>(sleepTime * activeWait);
        if (safeSleepTime.count() > 0LL)
            std::this_thread::sleep_for(safeSleepTime);
    }

    const auto currentTime = Type::now();
    _deltaTime = duration<float>(currentTime - _lastFrameTime).count();
    _lastFrameTime = currentTime;

    _actualFps = 1.0f / _deltaTime;
}

void Clock::onSettingsChanged() {
    _targetFps = _settings.getTargetFps();

    const std::chrono::duration<float> secondsPerFrame(1.0f / _targetFps);
    
    _targetFrameDuration = std::chrono::duration_cast<Type::duration>(secondsPerFrame);
}

}
