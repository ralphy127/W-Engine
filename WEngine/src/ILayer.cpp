#include "WEngine/ILayer.h"

namespace w_engine {

std::string buildLevelPath(LevelId levelId, std::string_view relativePath) {
    std::string path = "assets/levels/level_";
    if (levelId < 10) {
        path += '0';
    }
    if (levelId < 100) {
        path += '0';
    }
    path += std::to_string(levelId);
    path += '/';
    path += relativePath;
    return path;
}

} // namespace w_engine
