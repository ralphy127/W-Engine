#pragma once

#include "WEngine/Drawable.h"
#include "WEngine/IUpdatable.h"

namespace w_engine {

// to be implemented
class StaticEntity : public Drawable {
public:
    struct Config : Drawable::Config {
        
    };

    StaticEntity(Settings&, const Config&);
};

}
