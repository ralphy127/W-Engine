#pragma once

#include "Engine/HUDElement.h"
#include "Engine/IScalable.h"
#include "Engine/IHUDTextures.h"
#include "Engine/DynamicEntity.h"

namespace engine {

class HealthBar : public HUDElement, public IScalable {
public:
    HealthBar(utils::f2v size, IHUDTextures&, const DynamicEntity& player);

    void update(float deltaTime) override;
    void render(SDL_Renderer&, Camera&) override;

    void applyScale(float scale) override { _size *= scale; }

    void setSize(utils::f2v size) { _size = size; }

private:
    const DynamicEntity& _player;
    IHUDTextures& _textures;
    utils::f2v _size;
};

}
