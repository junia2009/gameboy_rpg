#include "game.h"
#include "../../platform/native/cart_test.h"
namespace uri::pin {
namespace {
void testIsland(test::Context& ctx){
    auto check=[&](bool ok,const char* msg){if(!ok)ctx.fail(msg);};
    if(!ctx.bootCart(title))return;
    ctx.shot("home");
    ctx.play({{kA,1,2,"start"},{kA,36,1,"launch"},{kStart,1,20,"pause"},{kB,1,2,nullptr},
        {kDown,1,1,nullptr},{kA,1,1,"build"},{kB,1,1,nullptr},{kDown,1,1,nullptr},
        {kA,1,1,"book"},{kB,1,1,nullptr},{kDown,1,1,nullptr},{kA,1,1,"help"}});
    Game g;auto& c=ctx.console;
    auto step=[&](int buttons){c.input().latch(buttons);g.update(c);};
    g.start();
    for(int frame=0;frame<3600 && g.page!=Intro && g.page!=Over;frame++){
        if(g.page==Ready)step(g.held && g.charge>=26?0:kA);
        else step(g.table.ball.y>216 && g.table.v.y>0?kLeft|kRight:0);
    }
    check(g.page==Intro && g.save.stars>=5,"launch to encounter");
    g.beginTrial();
    while(g.page==Trial)step(0);
    check(!g.won && g.save.stars>=6,"timeout keeps fruit");
    g=Game{};
    for(int area=0;area<3;area++){
        g.area=area;g.start();
        for(int i=0;i<4;i++){
            int kind=i==3?3:Game::challenge(3*area+i);
            g.mission();check(g.kind==kind,"mission order");g.beginTrial();
            while(g.page==Trial){
                int b=0;
                if(!kind && !g.delay && std::abs(g.cursor()-g.spot())<12)b=kA;
                if(kind==1)b=g.player<g.fallingX()?kRight:kLeft;
                if(kind==2 && !g.delay)b=g.hole()==0?kLeft:g.hole()==1?kA:kRight;
                if(kind==3)b=std::abs(g.bossX()-g.player)<16?(!g.delay?kA:0):g.bossX()>g.player?kRight:kLeft;
                if(kind==4 && g.elapsed>=144 && g.elapsed%5==0){
                    int seq=g.sequence(g.progress);b=seq==0?kLeft:seq==1?kA:kRight;
                }
                if(kind==5 && g.elapsed%60==46)b=kA;
                if(kind==6 && g.player==g.drift())b=g.player==48?kRight:kLeft;
                step(b);
            }
            check(g.won,"trial playable with buttons");step(0);
        }
        for(int j=0;j<3;j++){
            if(j==2)g.gain(4);
            check(g.save.build(area,j),"construct");
            check(!g.save.build(area,j),"no duplicate");
        }
        g.write(c);
    }
    Game reload;reload.enter(c);
    check(reload.save.count()==9 && reload.save.totalBuilt()==9 && reload.save.cleared==7,"persistence");
    reload.start();check(reload.rescue,"lighthouse");
    reload.page=Live;reload.table.ball.y=268;reload.update(c);
    check(!reload.rescue && reload.balls==3,"rescue used");
    reload.page=Live;reload.table.ball.y=268;reload.update(c);
    check(reload.balls==2,"drain");
    reload.ready();reload.page=Live;
    reload.table.ball.y=268;reload.guard=2;step(0);reload.update(c);
    check(!reload.protectedLaunch && reload.balls==2,"early save cannot loop");
    for(int side=0;side<2;side++){
        Edge e=rails[9+side];
        V axis=e.b-e.a, mid=(e.a+e.b)*.5f;
        V tangent=axis*(1/std::sqrt(axis.dot(axis)));
        V front={side?-tangent.y:tangent.y,-std::abs(tangent.x)};
        auto strike=[&](V point,V normal,bool powered){
            Table t;
            t.ball=point+normal*7.8f;
            t.v=normal*(-2.f);
            t.sling(e);
            float expected=powered?2.92f:.64f;
            check(std::abs(t.v.dot(normal)-expected)<.001f,"sling return speed");
            check(t.sound==(powered?2:0),"only powered face clicks");
        };
        strike(mid,front,true);
        strike(mid,front*(-1),false);
        strike(e.a,tangent*(-1),false);
        strike(e.b,tangent,false);
        strike(e.a,(front-tangent)*.70710678f,false);
        strike(e.b,(front+tangent)*.70710678f,false);
        for(int island=0;island<3;island++){
            Table lane;
            lane.ball={side?214.f:26.f,166};
            lane.v={0,2};
            bool kicked=false;
            for(int k=0;k<120 && lane.ball.y<231;k++){
                lane.tick(island,false,false);
                kicked|=lane.sound==2;
            }
            check(!kicked && lane.ball.y>=231,"return lane feeds flipper without kick");
        }
        Table b;b.ball={side?144.f:96.f,235};b.v={0,2};
        for(int k=0;k<5;k++)b.tick(0,!side,side);
        check(b.v.y< -3,"bat impulse");
    }
}
URI_CART_TEST("pinball",testIsland);
}
}
