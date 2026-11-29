#pragma once

#include "WEngine/HUDElement.h"
#include <vector>
#include <memory>

namespace w_engine {

class HUDManager {
public:
    HUDManager() { SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "HUD manager created"); };
    ~HUDManager() { SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "HUD manager destroyed"); }
    
    void addElement(std::unique_ptr<HUDElement> element);

    void update(float deltaTime);

    void renderAllVisibleElements(SDL_Renderer&, Camera&);

private:
    std::vector<std::unique_ptr<HUDElement>> _elements{};
};

}
