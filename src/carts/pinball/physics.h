#pragma once
#include <algorithm>
#include <cmath>

namespace uri::pin {
struct V {
    float x,y;
    V operator+(V b) const {return {x+b.x,y+b.y};}
    V operator-(V b) const {return {x-b.x,y-b.y};}
    V operator*(float k) const {return {x*k,y*k};}
    float dot(V b) const {return x*b.x+y*b.y;}
};
struct Edge {V a,b;};
constexpr Edge rails[]={
    {{12,198},{12,78}},{{12,78},{33,47}},{{33,47},{73,33}},
    {{73,33},{167,33}},{{167,33},{207,47}},{{207,47},{228,78}},
    {{228,78},{228,198}},{{12,198},{59,232}},{{228,198},{181,232}},
    {{37,171},{65,207}},{{203,171},{175,207}}
};
constexpr V reefs[3][4]={
    {{76,83},{164,83},{120,132},{120,54}},
    {{53,103},{187,103},{120,75},{120,151}},
    {{97,73},{164,116},{71,143},{191,62}}
};
struct Table {
    V ball{120,216},v{};
    float lift[2]{};
    int flash[4]{},hits=0,sound=0,stuck=0;
    static Edge bat(int side,float amount) {
        float angle=.42f-1.02f*amount,sign=side?-1:1;
        V pivot{side?181.f:59.f,232};
        return {pivot,pivot+V{sign*49*std::cos(angle),49*std::sin(angle)}};
    }
    // Closest point on a capsule. Reflect relative to the moving surface.
    bool contact(Edge e,float radius,float bounce,V tipVelocity={},float boost=0) {
        V axis=e.b-e.a;
        float u=std::clamp((ball-e.a).dot(axis)/std::max(.001f,axis.dot(axis)),0.f,1.f);
        V delta=ball-(e.a+axis*u);
        float d2=delta.dot(delta);
        if(d2>=radius*radius) return false;
        float d=std::sqrt(d2);
        V n=d<.001f?V{0,-1}:delta*(1/d);
        ball=ball+n*(radius-d+.01f);
        float speed=(v-tipVelocity*u).dot(n);
        if(speed>=0) return false;
        v=v+n*(boost-(1+bounce)*speed);
        return true;
    }
    void sling(Edge e) {
        // The switch runs along the upper, playfield-facing side, not the round caps.
        V axis=e.b-e.a, offset=ball-e.a;
        float along=offset.dot(axis);
        V inward=axis.x>0 ? V{axis.y,-axis.x} : V{-axis.y,axis.x};
        if(along>0 && along<axis.dot(axis) && offset.dot(inward)>0){
            if(contact(e,8,.81f,{},1.3f)) sound=2;
        } else {
            contact(e,8,.32f);
        }
    }
    void tick(int island,bool left,bool right) {
        hits=sound=0;
        for(int& f:flash) if(f) --f;
        constexpr int steps=6;
        for(int k=0;k<steps;k++){
            v.y+=.105f/steps;
            ball=ball+v*(1.f/steps);
            for(int i=0;i<2;i++){
                Edge old=bat(i,lift[i]);
                lift[i]=std::clamp(lift[i]+((i?right:left)?.23f:-.14f)/steps,0.f,1.f);
                Edge now=bat(i,lift[i]);
                if(contact(now,10,.48f,(now.b-old.b)*steps)) sound=1;
            }
            for(int i=0;i<9;i++)contact(rails[i],7,.81f);
            for(int i=9;i<11;i++)sling(rails[i]);
            for(int i=0;i<4;i++){
                V p=reefs[island][i];
                if(contact({p,p},i==3?16:20,.91f,{},flash[i]?0:2.6f) && !flash[i]){
                    hits|=1<<i; flash[i]=10;
                }
            }
            float speed=v.dot(v);
            if(speed>81) v=v*(9/std::sqrt(speed));
        }
        v=v*.999f;
        if(v.dot(v)<.18f && ball.y<233 && (ball.y<201 || ball.x<66 || ball.x>174)){
            if(++stuck>55){v={ball.x<120?2.7f:-2.7f,-4};stuck=0;}
        } else stuck=0;
    }
};
}
