#pragma once
#include "sumo.h"
#include "roll.h"
#include "island.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace uri::party {
enum Game { River, Rotor, Floes, Works, Vents, Rolling, Sumo, King, Count };
constexpr bool survival(Game game) {return game>=River && game<=Vents;}
constexpr const char* names[]={"げきりゅうくだり","ぐるぐるふうしゃ","しずむりゅうひょう","ぎゃくそうこうじょう","ぐつぐつかざん","ころころずもう","うりぼうずもう","おうさまのいす"};
constexpr const char* tips[]={
    "いわ・まるた・おおなみに ちゅうい",
    "みどりの ガードに とっしん きんし",
    "ひびの はいった こおりが しずむ！",
    "ベルトに さからい プレスを よけろ",
    "あかい わから にげろ！",
    "3びきを おとせ！ ひびに ちゅうい","どひょうの そとに おしだせ！","まんなかに 10びょう いよう"};
constexpr const char* hints[]={
    "まえを みて よこに よけよう",
    "ぎゃくかいてんの まえに ひかるよ",
    "しずむ まえに となりへ にげよう",
    "ベルトの むきが かわるよ",
    "ふんすいの いきおいで ふっとぶよ",
    "ぶつかる ちょくぜん B で はじく","3ばん しょうぶ！ ちゅうおうが ゆうり","あいてを おとすと すこし らく"};
constexpr int limits[]={24,20,22,22,20,24,24,25};
struct Random {
    uint32_t seed=78591;
    int pick(int n) {
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return int(seed%unsigned(n));
    }
    void draw(int* list) {
        for(int i=0;i<Count;++i) list[i]=i;
        for(int i=0;i<Count-1;++i) std::swap(list[i],list[i+pick(Count-i)]);
    }
};
struct V {
    float x=0,y=0;
    V operator+(V o) const {return {x+o.x,y+o.y};}
    V operator-(V o) const {return {x-o.x,y-o.y};}
    V operator*(float a) const {return {x*a,y*a};}
    float dot(V o) const {return x*o.x+y*o.y;}
    float len() const {return std::sqrt(dot(*this));}
    V unit() const {float l=len();return l>.001f?*this*(1/l):V{1,0};}
    V cap(float m) const {return len()>m?unit()*m:*this;}
};
inline V radial(float angle,float r) {return {r*std::cos(angle),r*std::sin(angle)};}
struct Body {
    Roll roll;
    V route,p,v,face{0,-1};
    int dash=0,cool=0,stun=0,out=0,warn=0,hazardLock=0,brace=0,braceWait=0;
};
enum Effect {Quiet, Rush, Hit, Splash, Collect, Warning};
}
