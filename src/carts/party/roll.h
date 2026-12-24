#pragma once
#include <cmath>

namespace uri::party {
// Unit quaternion. Z points towards the viewer, X right and Y down.
struct Roll {
    float w=1,x=0,y=0,z=0;
    static constexpr int radius=17;
    void advance(float dx,float dy) {
        float distance=std::sqrt(dx*dx+dy*dy);
        if(distance<.04f) return;
        float half=distance/(2*radius);
        float c=std::cos(half),k=std::sin(half)/distance;
        float a=-dy*k,b=dx*k;
        *this={c*w-a*x-b*y,c*x+a*w+b*z,c*y+b*w-a*z,c*z+a*y-b*x};
        float inv=1/std::sqrt(w*w+x*x+y*y+z*z);
        w*=inv;x*=inv;y*=inv;z*=inv;
    }
};
}
