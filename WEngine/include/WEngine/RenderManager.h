#pragma once

#include <SDL.h>
#include <SDL_image.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <Utils/Colors.h>
#include <Utils/Logging.h>
#include <Utils/i2v.h>

namespace w_engine {

class RenderManager {
public:
    RenderManager(SDL_Window&);
    ~RenderManager() { SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "Render manager destroyed"); }

    SDL_Renderer& getRenderer() { return *_renderer; }

    void setClearColor(SDL_Color color) { _clearColor = color; }

    /// @brief Sets fixed logical resolution with automatic aspect-ratio letterboxing.
    void setLogicalSize(const utils::i2v& logicalSize);

    /// @brief Clears window to black (letterbox bars) and fills viewport with _clearColor.
    void clear() const;

    /// @brief Presents the rendered content on the screen.
    void present() const { SDL_RenderPresent(_renderer.get()); }

private:
    /// @brief Managed SDL renderer pointer
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>
        _renderer{nullptr, SDL_DestroyRenderer};

    SDL_Color _clearColor{utils::colors::black};
    utils::i2v _logicalSize{0, 0};
};

}
