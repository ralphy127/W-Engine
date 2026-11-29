#include "Utils/SDLUtils.h"

namespace utils {

void SDLUtils::setRenderDrawColor(SDL_Renderer& renderer, SDL_Color color) {
    SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, color.a);
}

} // namespace utils
