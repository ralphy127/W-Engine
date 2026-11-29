#include "WEngine/HUDManager.h"
#include "Utils/Logging.h"

namespace w_engine {

namespace {

template <typename Fn>
void forEachValidElement(
    std::vector<std::unique_ptr<HUDElement>>& elements,
    const char* actionName,
    Fn&& fn) {

    for (auto it = elements.begin(); it != elements.end();) {
        if (!*it) {
            it = elements.erase(it);
            SDL_LogWarn(
                SDL_LOG_CATEGORY_APPLICATION,
                "HUD contained nullptr element while trying to %s, deleted silently.",
                actionName);
            continue;
        }
        fn(**it);
        ++it;
    }
}

} // namespace

void HUDManager::addElement(std::unique_ptr<HUDElement> element) {
    _elements.push_back(std::move(element));
}

void HUDManager::update(float deltaTime) {
    forEachValidElement(_elements, "update", [deltaTime](HUDElement& elem) {
        elem.update(deltaTime);
    });
}

void HUDManager::renderAllVisibleElements(SDL_Renderer& renderer, Camera& camera) {
    forEachValidElement(_elements, "render", [&renderer, &camera](HUDElement& elem) {
        elem.render(renderer, camera);
    });
}

}