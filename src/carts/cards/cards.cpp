#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "table.h"
#include <sstream>

namespace uri::cards {
namespace {
constexpr auto title="うりぼうカードクラブ";
constexpr auto key="cards.record.v1";
enum Game { Black, Poker, High };
enum Page { Lobby, Guide, Hit, Dealer, Swap, Bet, Call, Guess, Show, Result };
constexpr const char* names[]={"ブラックジャック","ドローポーカー","ハイ＆ロー"};
constexpr const char* roles[]={"ハイカード","ワンペア","ツーペア","スリーカード","ストレート",
    "フラッシュ","フルハウス","フォーカード","ストレートフラッシュ"};
const Sfx slide={{0,{2,2500,300,0.06f,0.25f,Wave::Noise}},{3,{1,220,100,0.04f,0.12f}}};

struct Club final:Scene {
    Page page=Lobby;
    Game game=Black;
    Deck deck;
    std::mt19937 rng;
    Hand you{},cpu{};
    int n=0,m=0,points=0,rival=0,stake=1,win=0,cursor=0,mask=0,changed=0;
    int record[3]{},clock=0,delay=0,deal=0;
    bool pause=false,fold=false;
    void enter(Console& c) override {
        std::istringstream data(c.loadData(key));
        for(auto& v:record) if(!(data>>v) || v<0 || v>999999) v=0;
        rng.seed(c.frame()+731);
    }
    void begin(Console& c) {
        rng.discard(c.frame()%101);
        deck.shuffle(rng);
        n=m=game==Poker?5:game==Black?2:1;
        for(int i=0;i<n;i++) { you[i]=deck.draw(); cpu[i]=deck.draw(); }
        stake=1; cursor=mask=changed=0; fold=false;
        deal=4*n+6;
        page=game==Poker?Swap:game==Black?Hit:Guess;
        if(game==Black && (total(you,n)==21 || total(cpu,m)==21)) {
            page=Dealer; delay=24;
        }
    }
    bool over() const { return game==High ? win<0 || deck.next==52 : std::max(points,rival)>=5; }
    void settle(Console& c,int result) {
        win=result;
        page=Result;
        if(win>0) points+=stake;
        if(win<0) rival+=stake;
        int old=record[game];
        if(game==High) record[game]=std::max(old,points);
        else if(points>=5 && old<999999) ++record[game];
        if(old!=record[game])
            c.saveData(key,to_string(record[0])+" "+to_string(record[1])+" "+to_string(record[2]));
        c.audio().play(win>0?sfx::loadDone():win<0?sfx::buzz():sfx::cancel());
    }
    void reveal(Console& c,int value,bool folded=false) {
        page=Show; delay=32; win=value; fold=folded;
        c.audio().play(slide);
    }
    void showdown(Console& c,int value) {
        stake=value;
        auto a=score(you),b=score(cpu);
        reveal(c,(a>b)-(a<b));
    }
    void update(Console& c) override {
        auto& in=c.input();
        bool a=in.pressed(kA),b=in.pressed(kB);
        int dir=int(in.pressed(kRight|kDown))-int(in.pressed(kLeft|kUp));
        ++clock;
        if(page==Lobby) {
            if(dir) {game=Game((game+3+dir)%3); c.audio().play(sfx::cursor());}
            if(a) {page=Guide; c.audio().play(sfx::confirm());}
            else if(b) c.goToMenu();
            return;
        }
        if(page==Guide) {
            if(b) page=Lobby;
            else if(a) {points=rival=0; begin(c);}
            return;
        }
        if(in.pressed(kStart)) {pause=!pause;return;}
        if(pause) {
            if(b) {pause=false; page=Lobby;}
            else if(a) pause=false;
            return;
        }
        if(deal) {
            if(deal%4==2) c.audio().play(slide);
            --deal; return;
        }
        switch(page) {
        case Result:
            if(b) page=Lobby;
            else if(a) {
                if(over()) { points=rival=0; begin(c); }
                else if(game==High) {
                    you[0]=cpu[0]; cpu[0]=deck.draw(); page=Guess; deal=10;
                } else begin(c);
            }
            break;
        case Guess:
            if(a||b) {
                int diff=rank(cpu[0])-rank(you[0]);
                reveal(c,diff==0?0:((diff>0)==a?1:-1));
            }
            break;
        case Hit:
            if(a) {
                you[n++]=deck.draw(); c.audio().play(slide);
                if(total(you,n)<21) break;
            }
            if(a||b) { page=Dealer; delay=27; }
            break;
        case Dealer:
            if(--delay==0) {
                if(total(you,n)<=21 && !(n==2 && total(you,n)==21) && total(cpu,m)<17) {
                    cpu[m++]=deck.draw(); delay=27; c.audio().play(slide);
                } else settle(c,blackjack(you,n,cpu,m));
            }
            break;
        case Swap:
            if(dir) { cursor=(cursor+dir+5)%5; c.audio().play(sfx::cursor()); }
            if(a) {mask^=1<<cursor; c.audio().play(sfx::confirm());}
            else if(b) {
                for(int i=0;i<5;i++) if(mask&(1<<i)) you[i]=deck.draw();
                changed=cpuDraw(cpu,deck);
                page=Bet; deal=12;
            }
            break;
        case Bet:
            if(a||b) {
                // Only the CPU's own cards and the public discard count inform its bet.
                auto hand=score(cpu);
                int strength=hand[0]>=2?94:hand[0]?42+hand[1]*2:14;
                int discarded=0;
                for(int i=0;i<5;i++) discarded+=(mask>>i)&1;
                strength+=4*(discarded-3);
                int roll=int(rng()%100);
                if(a) {
                    if(roll<strength+16) showdown(c,2);
                    else reveal(c,1,true);
                } else if(roll<strength) {page=Call; c.audio().play(sfx::confirm());}
                else showdown(c,1);
            }
            break;
        case Call:
            if(a) showdown(c,2);
            else if(b) reveal(c,-1,true);
            break;
        case Show:
            if(--delay==0) settle(c,win);
            break;
        default: break;
        }
    }

    void lobby(Screen& s) {
        center(s,19,"★  U R I B O U  ★",mint);
        center(s,35,"CARD CLUB",gold,2);
        for(int i=0;i<5;i++) {
            int d=std::abs(i-2);
            card(s,25+38*i,62+d*6-(i==2 && clock%70<35?2:0),8+i+13*(i%4));
        }
        for(int i=0;i<3;i++) panel(s,141+i*27,names[i],game==i);
        center(s,230,(game==High?"れんぞく せいかい  ":"つうさん しょうり  ")+to_string(record[game]),gold);
        center(s,258,"↑↓ えらぶ   A あそぶ   B ホーム");
    }
    void guide(Screen& s) {
        center(s,25,names[game],gold,2);
        s.blit(art::uribo(clock/14%2),100,55,{.scale=2});
        const char* tips[][6]={
            {"21 に ちかいほうが かち","22 いじょうで バースト","A は 1 か 11   J Q K は 10","ディーラーは 17 で とまる","さいしょの 21 が さいきょう","A ひく    B とめる"},
            {"5まいで つよい やくを つくろう","←→ と A で かえるふだを えらぶ","B で こうかん  0まい でも OK","ベットに のれば 2てんしょうぶ","おりたら 1てん まけ","CPU の こうかんまいすうに ちゅうもく"},
            {"つぎの カードを よそうしよう","2 が さいじゃく  A が さいきょう","おなじ すうじは ひきわけ","はずすまで なんかい あたる？","のこりの まいすうが ヒント","A たかい    B ひくい"}};
        center(s,97,game==High?"52 CARDS":"さきに 5てん とれば かち",mint);
        for(int i=0;i<6;i++) center(s,120+17*i,tips[game][i],i==5?gold:paper);
        center(s,232,"START で ポーズ",mint);
        center(s,257,"A はじめる    B もどる",gold);
    }
    void row(Screen& s,const Hand& hand,int count,int y,bool top) {
        int step=std::min(43,174/std::max(1,count-1));
        for(int i=0;i<count;i++) {
            bool marked=page==Swap && !top && (mask&(1<<i));
            bool hide=top && (((page==Hit || (game==Black && deal)) && i>0)||page==Swap||page==Bet||page==Call);
            int x=101+(2*i-count+1)*step/2;
            int lift=std::max(0,deal-4*(count-i-1)-2)*3;
            card(s,x,y-(marked?8:0)-lift,hide?-1:hand[i],marked);
            if(!top && page==Swap && cursor==i) art::drawArrow(s,x+16,y+61,2,gold);
        }
    }
    void draw(Console&,Screen& s) override {
        felt(s);
        if(page==Lobby) return lobby(s);
        if(page==Guide) return guide(s);
        bool open=page==Show || page==Result;
        center(s,15,names[game],gold);
        if(game==High) {
            center(s,40,"STREAK  "+to_string(points),paper,2);
            card(s,42,86,you[0]);
            card(s,159,86-deal*2,open?cpu[0]:-1);
            center(s,104,open?(win>0?"OK":win<0?"NO":"="):"?",gold,2);
            center(s,157,"NOW",mint,1,61); center(s,157,"NEXT",mint,1,178);
            int hi=0,lo=0;
            for(int i=deck.next-1;i<52;i++) {
                hi+=rank(deck.cards[i])>rank(you[0]);
                lo+=rank(deck.cards[i])<rank(you[0]);
            }
            if(!open) center(s,181,"HIGH "+to_string(hi)+"    LOW "+to_string(lo),gold);
            center(s,198,"BEST "+to_string(record[2])+"    LEFT "+to_string(52-deck.next+(!open)),mint);
        } else {
            string cpuInfo=game==Poker?(open?roles[score(cpu)[0]]:page==Swap?"???":to_string(changed)+"まい こうかん"):
                (page==Hit || deal)?"?":to_string(total(cpu,m));
            string yours=game==Poker?roles[score(you)[0]]:to_string(total(you,n));
            center(s,31,"CPU  "+cpuInfo,mint);
            row(s,cpu,m,43,true);
            center(s,111,"CPU "+to_string(rival)+"    / 5 /    YOU "+to_string(points),gold);
            row(s,you,n,136,false);
            center(s,206,"YOU  "+yours);
        }
        s.roundRect(12,221,216,53,ink,jade);
        switch(page) {
        case Hit: center(s,231,"21 に ちかづけよう",mint); center(s,252,"A ひく      B とめる"); break;
        case Dealer: center(s,242,"DEALER",gold); break;
        case Swap: center(s,231,"←→ えらぶ   A いれかえマーク",mint);
            center(s,252,mask?"B マークしたふだを こうかん":"B そのまま しょうぶ"); break;
        case Bet: center(s,231,"ベットする？",gold); center(s,252,"A 2てんベット   B チェック"); break;
        case Call: center(s,231,"CPU が ベット！",pink); center(s,252,"A 2てんしょうぶ   B おりる"); break;
        case Guess: center(s,231,"2 3 4 5 6 7 8 9 10 J Q K A",mint); center(s,252,"A HIGH      B LOW"); break;
        case Show: center(s,241,fold?(win>0?"CPU FOLD":"YOU FOLD"):"OPEN !",gold); break;
        case Result: {
            string label=win==0?"DRAW":win>0?"WIN":"LOSE";
            if(game==High && over()) label=win<0?"GAME OVER":"CLEAR";
            else if(over()) label="MATCH "+label;
            else if(fold) label=win>0?"CPU FOLD":"YOU FOLD";
            else if(game!=High && win) label+=string(win>0?" +":" -")+to_string(stake);
            center(s,226,label,win<0?pink:gold,2);
            center(s,254,over()?"A もういちど    B ロビー":"A つぎへ    B ロビー");
            break;
        }
        default: break;
        }
        if(pause) {
            s.blendRect(0,0,240,288,ink,10);
            s.roundRect(19,102,202,78,ink,gold);
            center(s,116,"PAUSE",gold,2);
            center(s,151,"A つづける   B ロビー");
        }
    }
};
struct Cart final:Cartridge {
    std::string_view title() const override { return cards::title; }
    std::string_view description() const override { return "トランプ 3しゅもく\nA:きどう"; }
    const Sprite& label() const override {
        static const Sprite sp=Sprite::fromArt({
            "..................","..111111..111111..","..111111..111111..",
            "..122121..111311..","..122221..113331..","..112211..133331..",
            "..111111..111311..","..111111..111111..","..111111..111111..",
            ".................."},Pal{jade,paper,red,ink});
        return sp;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Club>(); }
};
std::unique_ptr<Cartridge> make() { return std::make_unique<Cart>(); }
URI_REGISTER_CARTRIDGE(80,"cards",make);
}
}
