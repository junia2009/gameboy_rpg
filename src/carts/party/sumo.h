#pragma once
#include "../../core/input.h"
#include <algorithm>
#include <cmath>

namespace uri::party {
enum Move { Rest, Palm, Drive, Brace, Throw, Charge, Recoil };
constexpr const char* foes[]={"ももまる","あおのやま","むらさきおう"};
constexpr const char* moves[]={"","はりて","よりきり","ふんばり","うわてなげ","ぶちかまし",""};
struct Rikishi {
    float x=0,v=0,energy=100;
    int face=1,wait=0,pose=0,step=0;
    Move move=Rest;
    void show(Move m,int span) {move=m;pose=span;}
    void spend(float n) {energy=std::max(0.f,energy-n);}
    void tick() {
        if(wait) --wait;
        if(pose && !--pose) move=Rest;
        v*=.83f;
    }
    void walk(float amount) {
        x+=amount;
        if(std::abs(amount)>.1f) ++step;
    }
};
// Side-on bouts: planted feet, an arm's reach, and leverage at the straw line.
struct Bout {
    Rikishi me,cpu;
    int style=0,round=0,wins=0,clock=0,breakTime=0,still=0,hit=0,windup=0,plan=0;
    int held=0,buffer=0,throwTime=0,attacker=0,dust=0;
    float dustX=0,throwStart=0,throwEnd=0;
    bool won=false,finished=false,clash=false,signal=false;
    Move last=Rest,intent=Rest;
    static constexpr int length=18*60;
    void reset() {
        int n=round,w=wins,s=style;
        *this=Bout{};
        round=n;wins=w;style=s;
        me.x=82;cpu.x=158;cpu.face=-1;
        plan=65-9*round+style%11;
    }
    float gap() const {return std::abs(cpu.x-me.x);}
    bool tied() const {return gap()<43;}
    bool canThrow() const {
        return gap()<=55 && me.energy>=26 && !me.wait && me.move!=Recoil &&
               ((windup && windup<=15 && intent!=Palm) || cpu.move==Charge || cpu.move==Drive);
    }
    void impact(int who,Move move,int pause) {
        last=move;attacker=who;hit=14;still=pause;clash=true;
        dust=16;dustX=who?me.x:cpu.x;
    }
    void settle(bool win) {
        won=win;
        if(win) ++wins;
        breakTime=78;
        windup=0;
    }
    void strike(Rikishi& a,Rikishi& b,Move move) {
        bool charge=move==Charge;
        float power=charge?6.0f:3.7f;
        if(b.move==Brace && b.energy>0) {power*=.24f;b.spend(10);}
        else if(b.energy<15) power*=1.35f;
        if(&a==&cpu) power*=.80f+round*.1f;
        a.show(move,13);
        b.v=a.face*power;
        b.show(Recoil,charge?17:11);
        b.wait=std::max(b.wait,charge?18:12);
        b.spend(charge?16:7);
        impact(&a==&cpu,move,charge?5:3);
    }
    void counter() {
        me.spend(26);me.show(Throw,25);me.wait=28;
        cpu.show(Recoil,34);cpu.wait=40;
        throwStart=cpu.x;throwEnd=me.x-me.face*43;
        throwTime=24;windup=0;plan=75;
        cpu.v=me.v=0;
        impact(0,Throw,5);
    }
    void ai() {
        if(cpu.move==Recoil || cpu.wait) return;
        if(windup) {
            if(intent!=Palm && gap()>51) cpu.walk(cpu.face*.94f);
            if(!--windup) {
                if(intent==Charge) {
                    cpu.v=cpu.face*5.6f;cpu.show(Charge,15);
                } else if(intent==Palm) {
                    cpu.show(Palm,12);
                    if(gap()<=59) strike(cpu,me,Palm);
                } else cpu.show(Drive,39);
                cpu.spend(18);
                plan=80-11*round;
            }
            return;
        }
        if(cpu.move==Charge) {
            if(gap()<51) {cpu.v=0;strike(cpu,me,Charge); cpu.show(Palm,12);}
            return;
        }
        if(cpu.move==Drive) {
            if(!tied()) cpu.walk(cpu.face*1.42f);
            return;
        }
        if(cpu.move==Palm) return;
        if(plan) --plan;
        if(cpu.energy<18) {cpu.show(Brace,14);cpu.energy+=1.2f;return;}
        if(!plan && gap()<74) {
            int n=(clock/31+round+style)%4;
            intent=round==0?Charge:round==1?Drive:Palm;
            if(n==3) intent=round==2?Charge:Palm;
            if(gap()>56 && intent==Palm) intent=Charge;
            windup=(intent==Palm?21:31)-round*3;
            signal=true;return;
        }
        if(gap()>40) cpu.walk(cpu.face*(.53f+.12f*round));
        cpu.energy=std::min(100.f,cpu.energy+.36f);
    }
    void tick(const Input& in) {
        clash=signal=false;
        if(finished) return;
        if(breakTime) {
            if(!--breakTime) {
                if(round==2) finished=true;
                else {++round;reset();}
            }
            return;
        }
        if(in.pressed(kB)) buffer=-6;
        else if(in.pressed(kA)) buffer=6;
        if(still) {--still;return;}
        if(hit) --hit;
        if(dust) --dust;
        if(throwTime) {
            --throwTime;
            cpu.x=throwStart+(throwEnd-throwStart)*(24-throwTime)/24;
            if(!throwTime) {
                me.face=-me.face;cpu.face=-cpu.face;
                cpu.v=me.face*2.55f;
                dust=16;dustX=cpu.x;clash=true;still=4;
                if(cpu.x<27 || cpu.x>213) settle(true);
            }
            return;
        }
        ++clock;
        me.tick();cpu.tick();
        me.face=me.x<cpu.x?1:-1;cpu.face=-me.face;
        int dx=in.held(kRight)-in.held(kLeft);
        held=in.held(kA)?held+1:0;
        if(!me.wait && me.move!=Recoil) {
            if(buffer<0 && me.energy>0) {
                buffer=0;
                if(canThrow()) {counter();return;}
                me.spend(5);me.show(Brace,18);me.wait=16;
            } else if(buffer>0 && me.energy>=15) {
                buffer=0;
                me.spend(15);me.wait=19;me.show(Palm,12);
                me.walk(me.face*std::min(9.f,std::max(0.f,gap()-39)));
                if(gap()<57) {
                    // The last opponent can brace against predictable repeated slaps.
                    if(round==2 && !windup && cpu.move==Rest && cpu.energy>=55 && plan>15)
                        {cpu.show(Brace,12);cpu.spend(12);}
                    strike(me,cpu,Palm);
                    if(intent==Palm && windup) {windup=0;plan=43;}
                }
            } else if(held>=12 && me.energy>1 && me.move!=Brace) {
                me.show(Drive,2);me.spend(.91f);
                if(!tied()) me.walk(me.face*1.27f);
            } else {
                if(in.held(kB) && me.energy>0) {me.show(Brace,2);me.spend(.32f);}
                else if(!in.held(kA)) me.energy=std::min(100.f,me.energy+.65f);
                if(me.move==Rest && (dx!=me.face || gap()>40)) me.walk(dx*1.38f);
            }
        }
        buffer+=(buffer<0)-(buffer>0);
        ai();
        me.x+=me.v;cpu.x+=cpu.v;
        if(tied()) {
            float push=me.move==Drive?(cpu.move==Brace?.20f:.92f):0;
            if(cpu.move==Drive) push-=me.move==Brace?.16f:.76f+.11f*round;
            if(push) {
                float step=me.face*push;
                me.walk(step);cpu.walk(step);
                last=Drive;attacker=push<0;
                if(clock%9==0) {dust=10;dustX=push>0?cpu.x:me.x;}
            }
            float overlap=std::max(0.f,38-(cpu.x-me.x)*me.face);
            float share=me.move==Brace?.1f:cpu.move==Brace?.9f:.5f;
            me.x-=me.face*overlap*share;
            cpu.x+=me.face*overlap*(1-share);
        }
        if(cpu.x<27 || cpu.x>213) {
            if(attacker) last=Rest;
            settle(true);
        } else if(me.x<27 || me.x>213) {
            if(!attacker) last=Rest;
            settle(false);
        }
        else if(clock>=length) settle(std::abs(me.x-120)<std::abs(cpu.x-120));
    }
};
}
