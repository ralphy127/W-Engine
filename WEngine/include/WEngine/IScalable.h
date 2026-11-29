#pragma once

namespace w_engine {

class IScalable {
public:
    virtual ~IScalable() = default;
    
    virtual void applyScale(float scale) = 0;
};
}