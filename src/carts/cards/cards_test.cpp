#include "../../platform/native/cart_test.h"
#include "rules.h"

namespace uri::cards {
namespace {
void run(test::Context& ctx) {
    auto check=[&](bool ok,const char* msg){if(!ok) ctx.fail(msg);};
    check(total({12,25,8},3)==12 && total({12,25,7},3)==21,"soft aces");
    check(blackjack({12,8},2,{1,6,8},3)==1,"natural beats 21");
    check(blackjack({8,8,1},3,{12,8},2)==-1,"bust");
    check(blackjack({12,8},2,{25,26+9},2)==0,"push");
    check(score({12,0,1,2,3})==Score{8,5},"wheel");
    check(score({12,25,11,6,7})>score({12,25,11,6,5}),"kicker");
    check(score({12,25,11,24,7})>score({11,24,10,23,12}),"two pair");
    std::array<int,9> counts{};
    for(int a=0;a<48;a++) for(int b=a+1;b<49;b++)
        for(int c=b+1;c<50;c++) for(int d=c+1;d<51;d++)
            for(int e=d+1;e<52;e++) ++counts[score({a,b,c,d,e})[0]];
    check(counts==std::array<int,9>{1302540,1098240,123552,54912,10200,5108,3744,624,40},"all five-card hands");
    std::mt19937 rng(137);
    Deck deck;
    for(int i=0;i<500;i++) {
        deck.shuffle(rng);
        bool seen[52]{};
        for(auto id:deck.cards) { check(!seen[id],"duplicate"); seen[id]=true; }
        Hand h{};
        for(int j=0;j<5;j++) h[j]=deck.draw();
        auto old=score(h);
        int n=cpuDraw(h,deck);
        check(n<=3 && deck.next==5+n && (old[0]<4 || n==0),"cpu redraw");
    }
    if(!ctx.bootCart("うりぼうカードクラブ")) return;
    ctx.shot("lobby");
    ctx.play({{kA,1,3,"rules"},{kA,1,35,"blackjack"},{kB,1,160,"dealer"}});
    for(auto name:{"poker","highlow"}) {
        ctx.play({{kStart,1,3,"pause"},{kB,1,3,nullptr},{kDown,1,3,nullptr},
                  {kA,1,3,nullptr},{kA,1,36,name},{kA,1,38,"choice"}});
        if(std::string_view(name)=="poker")
            ctx.play({{kB,1,25,"bet"},{kA,1,46,"open"}});
    }
    ctx.play({{kStart,1,2,nullptr},{kB,1,2,nullptr},{kB,1,80,"home"}});
}
URI_CART_TEST("cards",run);
}
}
