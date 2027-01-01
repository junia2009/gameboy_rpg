#include "lost.h"
#include "../../platform/native/cart_test.h"
namespace uri::lost {
namespace {
void testLost(test::Context& ctx){
    if(!ctx.bootCart(title))return;
    ctx.play({{kStart,1,4,"camp"},{kA,1,4,"map"},{kA,1,4,"dig"}});
    auto& c=ctx.console;
    auto check=[&](bool ok,const char* msg){if(!ok)ctx.fail(msg);};
    Game g;
    auto tap=[&](int k){c.input().latch(k);g.update(c);c.input().latch(0);g.update(c);};
    g.enter(c);
    check(g.active==1,"autosaved expedition");
    for(int j=0;j<16;j++){
        g.page=Map;g.site=j/4;tap(kA);
        check(g.page==Dig&&!g.level[g.id],"new fossil");
        for(int i=0;i<48&&g.page==Dig;i++){
            g.cell=i;
            if(g.hidden[i])for(int n=0;n<6&&g.rock[i];n++)tap(kA);
        }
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
    g.expedition();g.tool=1;g.excavate(c);check(g.intact()<100,"fragile bone");
    ctx.storage[key]="bad";
    Game bad;bad.enter(c);check(bad.page==Story,"invalid save");
}
URI_CART_TEST("lost",testLost);
}
}
