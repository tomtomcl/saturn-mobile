#pragma once
#include <algorithm>
#include <cmath>
namespace saturn {
// Relative vertical drag. Incremental movement avoids jumps on click or modifier changes.
struct RotaryDrag {
    double previousY=0;
    float value=0;
    void begin(double y,float v){previousY=y;value=std::max(0.f,std::min(1.f,v));}
    float move(double y,bool fine){
        if(!std::isfinite(y))return value;
        double delta=(previousY-y)/(fine?1200.0:150.0);
        previousY=y;value=float(std::max(0.0,std::min(1.0,double(value)+delta)));return value;
    }
};
}
