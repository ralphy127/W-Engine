#include "Engine/HUDManager.h"
#include "Utils/Logging.h"

namespace engine {

void HUDManager::addElement(std::unique_ptr<HUDElement> element) {
    _elements.push_back(std::move(element));
}

void HUDManager::update(float deltaTime) {
    for (auto it = _elements.begin(); it != _elements.end();) {
        if (!*it) {
            it = _elements.erase(it);
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                        "HUD contained nullptr element while trying to update, deleted silently.");
        }
        else {
            (*it++)->update(deltaTime);
        }
    } 
}

void HUDManager::renderAllVisibleElements(SDL_Renderer& renderer, Camera& camera) {
    for (auto it = _elements.begin(); it != _elements.end();) {
        if (!*it) {
            it = _elements.erase(it);
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                        "HUD contained nullptr element while trying to render, deleted silently.");
        }
        else {
            (*it++)->render(renderer, camera);
        }
    }
}

}