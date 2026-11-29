#pragma once

#include <SDL.h>
#include "Utils/f2v.h"
#include "WEngine/Camera.h"

namespace w_engine {

class HUDElement {
public:
    virtual ~HUDElement() = default;

    virtual void update(float deltaTime) = 0;
    virtual void render(SDL_Renderer&, Camera&) = 0;

    void setPos(utils::f2v pos) { _pos = pos; }
    void setVisibility(bool visibile) { _visible = visibile; }

protected:
    utils::f2v getPos() const { return _pos; }
    bool isVisible() const { return _visible; }

private:
    utils::f2v _pos;
    bool _visible{true};
};

}
