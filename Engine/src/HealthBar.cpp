#include "Engine/HealthBar.h"

namespace engine {

HealthBar::HealthBar(utils::f2v size, IHUDTextures& textures, const DynamicEntity& player)
    : _player{player},
      _textures{textures},
      _size{size} {}

void HealthBar::update(float deltaTime) {
    ;
}

void HealthBar::render(SDL_Renderer& renderer, Camera& camera) {
    if (!isVisible())
        return;

    const auto pos = getPos();
    const auto textureRect = camera.worldToViewport(pos, _size);
    auto& texture = _textures.getTexture(HUDType::HealthBar);
    const auto flip = SDL_RendererFlip::SDL_FLIP_NONE;

    if (SDL_RenderCopyEx(&renderer, &texture, nullptr, &textureRect, 0, nullptr, flip) < 0)
        throw std::runtime_error(std::string("SDL_RenderCopyEx error: ") + SDL_GetError()
                                 + "while rendering health bar");
}

}