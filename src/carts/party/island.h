#pragma once
#include <algorithm>
#include <cmath>

namespace uri::party {
// Number the wedges clockwise, starting at the right edge. Each loss cuts
// a notch in the shore, leaving a continuous path back to the centre.
struct Island {
    static constexpr int sides=10, outer=107, middle=73, core=43, warning=55;
    static constexpr float angle=6.283185307f/sides;
    int falls[sides][2]{};
    static int sector(float x,float y) {
        float a=std::atan2(y,x);
        if(a<0) a+=angle*sides;
        return std::min(sides-1,int(a/angle));
    }
    template<class Generator> void plan(Generator& rng) {
        int order[sides];
        for(int i=0;i<sides;++i) order[i]=i;
        for(int i=0;i<sides-1;++i) std::swap(order[i],order[i+rng.pick(sides-i)]);
        // Interleave the layers so deep notches appear before the last
        // outer piece drops. Never remove a piece under a surviving one.
        int outerIndex=0,innerIndex=0,at=135;
        for(int step=0;step<sides*2;++step) {
            bool inner=outerIndex==sides || (step>=5 && step%2==1);
            if(inner) falls[order[innerIndex++]][1]=at;
            else falls[order[outerIndex++]][0]=at;
            at+=78-step*2;
        }
    }
    int edge(int sector,int frame) const {
        return frame<falls[sector][0]?outer:frame<falls[sector][1]?middle:core;
    }
    bool supported(float x,float y,int frame,int margin=0) const {
        int r=edge(sector(x,y),frame)-margin;
        return x*x+y*y<=r*r;
    }
};
}
