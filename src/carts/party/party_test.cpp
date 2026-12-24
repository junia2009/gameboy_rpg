#include "../../platform/native/cart_test.h"
#include "games.h"

namespace uri::party {
namespace {
void run(test::Context& ctx) {
    Random r;
    Input in;
    Round g;
    auto check=[&](bool v,const char* why){if(!v)ctx.fail(why);};
    for(int i=0;i<100;i++) {
        int order[Count];
        r.draw(order);
        check(order[0]!=order[1] && order[1]!=order[2] && order[0]!=order[2],"distinct games");
        g.begin(Game(i%Count),r);
        for(int j=0;j<=g.limit()+300 && !g.done;j++) {
            in.latch((j%53==0?kA:0)|(1<<r.pick(4)));
            g.tick(in,r);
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
    in.reset();g.tick(in,r);
    check(!g.done && !g.b[1].out,"last safe frame");
    g.tick(in,r);
    check(g.done && g.b[0].out && g.b[1].out,"collapse affects both player and CPU");
    Roll spin;
    spin.advance(Roll::radius*1.5707963f,0);
    check(std::abs(spin.y-.7071068f)<.001f && spin.x==0,"quarter roll to the right");
    spin.advance(0,18);spin.advance(0,-18);
    spin.advance(-Roll::radius*1.5707963f,0);
    check(std::abs(spin.w-1)<.001f,"reverse the path to restore the face");
    g.begin(Rolling,r);
    in.reset();g.tick(in,r);
    check(g.b[0].roll.w==1 && g.count==4,"resting balls");
    g.b[3].p={0,70};g.b[0].p={0,0};g.b[1].p={35,0};g.b[1].v={-3,0};
    in.latch(kB);g.tick(in,r);
    check(g.impact && g.b[1].v.x>6 && g.guardWait,"timed deflection");
    for(int i=1;i<4;i++) g.b[i].p=radial(i*1.57f,110);
    in.reset();
    for(int n=0;n<6;n++) g.tick(in,r);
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
    g.begin(Harvest,r);
    in.reset();in.latch(kA);g.tick(in,r);in.latch(kB);g.tick(in,r);
    check(!g.b[0].dash && g.b[0].p.len()<11,"brake cancels dash");
    g.begin(Smash,r);
    in.reset();
    in.latch(kA);
    g.tick(in,r);
    check(g.b[0].v.y<-5 && g.b[0].cool,"dash");
    g.b[0].p={0,0};g.b[0].v={6,0};g.b[1].p={23,0};g.collide(0,1);
    check(g.b[1].v.x>6 && g.b[1].stun,"impact");
    g.begin(Goal,r);
    in.reset();
    for(int n=0;n<3;n++) {
        g.b[1].out=0;g.b[1].p={99,0};
        g.tick(in,r);
    }
    check(g.done && g.score==100,"three goals");
    g.begin(Smash,r);
    for(int i=1;i<6;i++) g.b[i].p=radial(i*1.25f,103);
    g.tick(in,r);
    check(g.score==100 && g.done,"barrels");
    ctx.storage["party.records.v1"]="33 20 10 30 40 66 272";
    if(!ctx.bootCart("うりぼうパーティ"))return;
    ctx.shot("title");
    for(const char* name:{"rolling","sumo","harvest","smash","storm","king","goal"}) {
        ctx.play({{kA,1,1,nullptr},{kA,1,77,name},{kStart,1,3,"pause"},
                  {kB,1,1,nullptr},{kRight,1,1,nullptr}});
    }
    ctx.play({{kDown,1,2,"cup"},{kA,1,1,"guide"}});
    for(int i=0;i<3;i++) {
        ctx.play({{kA,1,4650,"result"}});
        if(i<2) ctx.play({{kA,1,1,nullptr}});
    }
    check(ctx.storage["party.records.v1"].find(" 272 ")!=std::string::npos,"legacy challenge best");
    ctx.play({{kB,1,1,nullptr},{kB,1,100,"home"}});
}
URI_CART_TEST("party",run);
}
}
