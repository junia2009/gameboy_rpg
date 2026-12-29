#include "../../platform/native/cart_test.h"
#include "games.h"

namespace uri::party {
namespace {
void run(test::Context& ctx) {
    Random r;
    Input in;
    Round g;
    auto check=[&](bool v,const char* why){if(!v)ctx.fail(why);};
    static_assert(Count==8);
    for(int i=0;i<100;i++) {
        int order[Count];
        r.draw(order);
        check(order[0]!=order[1] && order[1]!=order[2] && order[0]!=order[2],"distinct games");
        g.begin(Game(i%Count),r);
        for(int j=0;j<=g.limit()+300 && !g.done;j++) {
            in.latch((j%53==0?kA:0)|(1<<r.pick(4)));
            g.tick(in);
        }
        check(g.done && g.score>=0 && g.score<=100,"bounded play");
    }
    for(int i=0;i<40;i++) {
        g.begin(Rolling,r);
        for(int k=0;k<Island::sides;k++) {
            auto* at=g.island.falls[k];
            check(at[0]>120 && at[1]>at[0] && at[1]<g.limit(),"outside falls first");
            float a=(k+.5f)*Island::angle;
            for(int layer=0;layer<2;layer++) {
                V p=radial(a,layer==0?100:64);
                check(g.island.supported(p.x,p.y,at[layer]-1) &&
                      !g.island.supported(p.x,p.y,at[layer]),"solid through warning only");
            }
            V inner=radial(a,42);
            check(g.island.supported(inner.x,inner.y,g.limit()),"continuous centre");
        }
    }
    g.begin(Rolling,r);
    g.frame=g.island.falls[0][0]-2;
    g.b[0].p=radial(.08f,98);
    g.b[1].p=radial(.5f,98);
    g.b[2].p={-24,0};g.b[3].p={24,0};
    in.reset();g.tick(in);
    check(!g.done && !g.b[1].out,"last safe frame");
    g.tick(in);
    check(g.done && g.b[0].out && g.b[1].out,"collapse affects both player and CPU");
    // Every survival game has the same two paths to victory. A simultaneous
    // knockout or a fall on the final frame is still a loss.
    for(Game id:{River,Rotor,Floes,Works,Vents}) {
        in.reset();g.begin(id,r);
        for(int i=1;i<4;i++) g.b[i].p={180.f*i,0};
        g.tick(in);
        check(g.done && !g.b[0].out && g.score==100,"clear by ring-outs");
        g.begin(id,r);g.frame=g.limit()-1;
        g.tick(in);
        check(g.done && g.survived() && g.score==80,"win by surviving");
        g.begin(id,r);g.frame=g.limit()-1;
        for(int i=0;i<4;i++) g.b[i].p={180.f*(i+1),0};
        g.tick(in);
        check(g.done && !g.survived() && g.score<80,"fall overrides victory");
        g.begin(id,r);
        g.b[0].p={88,0};g.b[1].p={54,0};g.b[1].v={6,0};g.b[1].dash=5;
        g.b[3].p={0,68};
        for(int j=0;j<14 && !g.done;j++)g.tick(in);
        check(g.done && g.b[0].out,"opponent can push player off");
    }
    Stage st;
    for(int obstacle=0;obstacle<4;obstacle++) {
        st.id=River;st.seed=obstacle;
        st.time=0;
        V prev=st.obstaclePos();
        check(prev.y<-100,"obstacle begins beyond bow");
        for(int f=1;f<128;f++) {
            st.time=f;
            V now=st.obstaclePos();
            check(now.x==prev.x && now.y>prev.y,"bow to stern without side entry");
            prev=now;
        }
        check(prev.y>100,"clear stern before next approach");
        st.time=78;
        Body a;a.p=st.obstaclePos();
        check(st.hit(a) && a.v.y>0 && a.stun && !st.hit(a),"river hit and brief protection");
    }
    Random wind;
    int idleWins=0;
    in.reset();
    for(int i=0;i<100;++i) {
        g.begin(Rotor,wind);
        for(int f=0;f<1500 && !g.done;f++) g.tick(in);
        if(!g.b[0].out) ++idleWins;
    }
    check(idleWins<5,"windmill opponents should punish standing still");
    g.begin(Rotor,wind);
    g.b[0].p={0,0};g.b[1].p={32,0};
    g.b[0].dash=4;g.b[0].v={6,0};g.b[1].brace=10;
    g.collide(0,1);
    check(g.b[0].v.x<0 && g.b[0].stun && !g.b[1].brace,"windmill visible counter");
    st.id=Rotor;st.time=150;
    Body blade;blade.p=st.arm()*77;
    check(st.hit(blade) && blade.v.len()>5,"rotating blade");
    st.id=Floes;st.time=Stage::sinkAt-1;
    int lost=0;
    for(int i=0;i<9;i++) {
        V p{float(i%3-1)*66,float(i/3-1)*66};
        check(st.solid(p),"floe supports through warning");
        lost+=!st.solid(p,1);
    }
    check(lost==2,"pair of floes sinks");
    st.id=Works;st.time=85;
    Body press;press.p={st.pistonX(),float(st.pistonRow()-1)*66};
    check(st.hit(press) && st.belt({})==-st.belt({},180),"press and reversing belts");
    st.id=Vents;st.time=134;st.update({60,0});
    Body hot;hot.p={67,0};
    check(!st.hit(hot),"eruption preview safe");
    st.time=186;
    check(st.hit(hot) && hot.v.x>0,"steam blast");
    // No rival contact: each arena can cause a ring-out on its own.
    for(Game id:{River,Rotor,Floes,Works,Vents}) {
        g.begin(id,r);g.count=1;
        g.stage.seed=0;
        if(id==River) {
            g.stage.time=98;
            g.b[0].p={float(g.stage.lane()),75};
        } else if(id==Rotor) {
            g.stage.time=99;
            g.b[0].p={93,0};
        } else if(id==Floes) {
            g.stage.time=Stage::sinkAt-1;
            for(int i=0;i<9;i++) if(g.stage.sinks(i,0))
                g.b[0].p={float(i%3-1)*66,float(i/3-1)*66};
        } else if(id==Works) {
            g.b[0].p={90,0};
        } else {
            g.stage.time=185;g.stage.vents[0]={50,0};g.b[0].p={58,0};
        }
        g.frame=g.stage.time;
        for(int j=0;j<38 && !g.done;j++)g.tick(in);
        check(g.done && g.b[0].out,names[id]);
    }
    Roll spin;
    spin.advance(Roll::radius*1.5707963f,0);
    check(std::abs(spin.y-.7071068f)<.001f && spin.x==0,"quarter roll to the right");
    spin.advance(0,18);spin.advance(0,-18);
    spin.advance(-Roll::radius*1.5707963f,0);
    check(std::abs(spin.w-1)<.001f,"reverse the path to restore the face");
    g.begin(Rolling,r);
    in.reset();g.tick(in);
    check(g.b[0].roll.w==1 && g.count==4,"resting balls");
    g.b[3].p={0,70};g.b[0].p={0,0};g.b[1].p={35,0};g.b[1].v={-3,0};
    in.latch(kB);g.tick(in);
    check(g.impact && g.b[1].v.x>6 && g.guardWait,"timed deflection");
    for(int i=1;i<4;i++) g.b[i].p=radial(i*1.57f,110);
    in.reset();
    for(int n=0;n<6;n++) g.tick(in);
    check(g.done && g.score==100,"last pig on the island");
    Bout m;
    auto fight=[&](int buttons) {in.latch(buttons);m.tick(in);};
    in.reset();m.reset();
    m.cpu.x=m.me.x+44;
    fight(kA);
    check(m.last==Palm && m.cpu.v>0 && m.still,"palm connects");
    in.reset();m.reset();
    m.cpu.x=m.me.x+40;m.me.x=81;m.held=14;
    float before=m.cpu.x;
    in.latch(kA);fight(kA);
    check(m.last==Drive && m.cpu.x>before && m.me.energy<100,"drive");
    in.reset();m.reset();
    m.cpu.x=124;m.windup=12;m.intent=Charge;fight(kB);
    check(m.throwTime && m.last==Throw && m.me.energy<80,"counter");
    for(int j=0;j<29;j++)fight(0);
    check(m.cpu.x<m.me.x && m.me.face==-1,"throw switches sides");
    in.reset();m.reset();
    m.cpu.x=124;m.windup=1;m.intent=Palm;fight(kB);
    check(!m.throwTime && std::abs(m.me.v)<1,"guard");
    in.reset();m.reset();
    for(int t=0;t<4500 && !m.finished;t++)fight(m.me.face>0?kRight:kLeft);
    check(m.finished && m.round==2 && m.wins==0,"walking alone cannot sweep the tournament");
    g.begin(King,r);
    in.reset();in.latch(kA);g.tick(in);in.latch(kB);g.tick(in);
    check(!g.b[0].dash && (g.b[0].p-V{0,59}).len()<11,"brake cancels dash");
    g.begin(King,r);
    in.reset();
    in.latch(kA);
    g.tick(in);
    check(g.b[0].v.y<-5 && g.b[0].cool,"dash");
    g.b[0].p={0,0};g.b[0].v={6,0};g.b[1].p={23,0};g.collide(0,1);
    check(g.b[1].v.x>6 && g.b[1].stun,"impact");
    ctx.storage["party.records.v1"]="100 20 10 30 100 66 272 100";
    if(!ctx.bootCart("うりぼうパーティ"))return;
    ctx.shot("title");
    for(const char* name:{"river","rotor","floes","works","vents","rolling","sumo","king"}) {
        ctx.play({{kA,1,1,nullptr},{kA,1,77,name},{kStart,1,3,"pause"},
                  {kB,1,1,nullptr},{kRight,1,1,nullptr}});
    }
    ctx.play({{kDown,1,2,"cup"},{kA,1,1,"guide"}});
    for(int i=0;i<3;i++) {
        ctx.play({{kA,1,4650,"result"}});
        if(i<2) ctx.play({{kA,1,1,nullptr}});
    }
    check(ctx.storage["party.records.v1"].starts_with("100 20 10 30 100 66 272 100 "),"preserve all v1 slots");
    ctx.play({{kB,1,1,nullptr},{kB,1,100,"home"}});
}
URI_CART_TEST("party",run);
}
}
