#include "lost.h"
#include "../../platform/native/cart_test.h"
namespace uri::lost {
namespace {
void testLost(test::Context& ctx){
    if(!ctx.bootCart(title))return;
    ctx.play({{kStart,1,4,"camp"},{kA,1,4,"map"},{kA,1,4,"dig"}});
    auto& c=ctx.console;
    auto check=[&](bool ok,const char* msg){if(!ok)ctx.fail(msg);};
    Game opening;
    for(int i=0;i<4;i++){
        c.input().latch(kA);opening.update(c);c.input().latch(0);opening.update(c);
    }
    check(opening.page==Dig&&opening.lesson==1&&opening.id==0,"story leads to mother");
    Game g;
    auto tap=[&](int k){c.input().latch(k);g.update(c);c.input().latch(0);g.update(c);};
    g.enter(c);
    check(g.active==1,"autosaved expedition");
    string original=ctx.storage[key];
    tap(kSelect);
    for(int k=0;k<7;k++)tap(kA);
    check(g.preview&&g.preview->found()==1,"practice opening and excavation");
    tap(kStart);
    check(!g.preview&&g.page==Camp&&g.active==1&&g.found()==0&&original==ctx.storage[key],"practice keeps real dig");
    for(int j=0;j<16;j++){
        g.page=Map;g.site=j/4;tap(kA);
        check(g.page==Dig&&!g.level[g.id],"new fossil");
        if(j==0){
            tap(kA);check(g.lesson==2&&g.rock[19]==1,"guided hammer");
            tap(kA);check(g.lesson==3&&g.found()==1,"lift a connected pair");
            tap(kA);
        }
        tap(kSelect);tap(kA);tap(kA);tap(kA);check(g.page==Dig,"guide");
        tap(kL);check(g.pings==1&&g.reveal,"scan");
        for(int k=0;k<180&&g.page==Dig;k++){
            int best=-1,score=0;
            for(int i=0;i<48;i++){
                if(g.hidden[i]&&g.rock[i]==1){best=i;score=99;break;}
                int v=0;
                for(int u=0;u<48;u++)if(g.near(i,u)<=1&&g.hidden[u]&&g.rock[u]>1)v++;
                if(v>score){score=v;best=i;}
            }
            if(best<0)break;
            g.cell=best;g.tool=score==99?0:1;tap(kA);
            if(g.page==Dusk)tap(kA);
        }
        check(g.page==Unearthed&&g.intact()==100,"careful excavation");
        tap(kA);
        check(g.page==Fit&&g.intact()==100,"safe brush");
        Game resume;resume.enter(c);
        check(resume.active==2&&resume.found()==6,"lab restore");
        for(int i=0;i<6&&g.page==Fit;i++){
            if(g.piece[i]==i)continue;
            g.slot=i;tap(kA);
            for(int n=0;n<6;n++)if(g.piece[n]==i)g.slot=n;
            tap(kA);
        }
        check(g.page==Light,"choose a light");
        if(j%2)tap(kRight);
        tap(kA);
        check(g.moon[g.id]==j%2,"restoration path");
        check(g.page==Hatch&&g.count()==j+1,"revival");
        for(int n=0;n<50;n++)tap(0);
        tap(kA);
        if(g.page==Letter)tap(kA);
        if(j==15){check(g.page==Ending,"museum finale");tap(kA);g.menu=2;tap(kA);}
        check(g.page==Park,"park");
        g.food=g.favorite();tap(kA);
        check(g.level[g.pet]==3-j%2,"care");
        tap(kStart);
        for(int n=0;n<240&&g.page==Run;n++)tap(g.age%88==45?kA:0);
        check(g.page==Park&&g.hits==5&&g.level[g.pet]==4-j%2,"walk");
    }
    Game last;last.enter(c);check(last.count()==16&&!last.active,"full collection");
    g.page=Shop;tap(kA);check(g.upgrade==1,"drill upgrade");
    g.expedition();g.page=Dig;g.tool=0;
    tap(kA);check(!g.moves,"brush cannot mine rock");
    for(int i=0;i<48;i++)if(g.hidden[i]){g.cell=i;break;}
    g.tool=1;g.rock[g.cell]=1;g.sun=0;tap(kA);
    check(g.page==Dusk,"night");
    tap(kA);check(g.day==2&&!g.bonus()&&g.rock[g.cell]==1,"next day keeps dig");
    tap(kA);check(g.intact()<100,"fragile bone");
    for(int n=0;n<1000;n++){
        g.site=n%4;g.expedition();
        for(int j=1;j<=6;j++)check(g.left(j)>=2,"shape generated");
    }
    for(int a=0;a<4;a++){
        g.site=a;g.expedition();g.page=Dig;
        for(int i=0;i<48;i++)if(g.seam(i)){g.cell=i;break;}
        g.rock[g.cell]=1;g.tool=0;g.sun=1;
        int prev=g.coins;
        tap(kA);
        check(!g.rock[g.cell]&&(a==0?g.coins==prev+8:a==1?g.pings==3:a==2?g.bursts==5:g.sun==5),"seam reward");
        Game re;re.enter(c);check(re.active==1&&!re.seam(g.cell),"mineral remains mined");
    }
    ctx.storage[key]="44 125 1 1 0 0 0 4";
    for(int i=0;i<64;i++)ctx.storage[key]+=" 0";
    for(int i=0;i<48;i++)ctx.storage[key]+=" 2";
    for(int i=0;i<48;i++)ctx.storage[key]+=i<6?" 1":" 0";
    ctx.storage[key]+=" 0 2 1 3 4 5";
    Game old;old.enter(c);check(old.active==1&&old.coins==125&&old.hidden[5]==6,"old dig migration");
    ctx.storage[key]="bad";
    Game bad;bad.enter(c);check(bad.page==Story,"invalid save");
}
URI_CART_TEST("lost",testLost);
}
}
