#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "ocean.h"
#include <cstdio>

namespace uri::abyss {
namespace {
const Song tide{86,true,{
    "@1 v6 q7 o5 l8 e r b4 a g e4 | d r a4 g e d4 | c e g b >c4 <b g | a4 g e d2",
    "@5 v9 q7 o2 l4 e b >e <b | d a >d <a | c g >c <g | d a e b"}};
const Song below{68,true,{
    "@0 v5 q7 o5 l8 e4 r4 b4 r4 | >c4 <b a r2 | g4 r4 d4 e4 | c4 e g b2",
    "@5 v9 o2 l2 e b c g a e d b"}};
void specimen(Screen& s,int i,int x,int y,int t) {
    Color c=i%2?aqua:lilac;
    int wave=int(3*std::sin(t*.07));
    if (i==11) { whale(s,x,y,t,aqua); return; }
    glow(s,x,y,26,c);
    if (i==1 || i==5 || i==3 || i==8) {
        for(int k=-2;k<=2;++k) for(int j=0;j<18;++j)
            s.pset(x+k*4+int(3*std::sin(j*.39+k+t*.08)),y+j,c);
        int w=i==1||i==5?14+wave:7;
        oval(s,x,y-6,w,w==7?14:10,mix(blue,c,7));
        oval(s,x,y-9,w-3,5,c);
        s.hline(x-w,y,2*w,ice);
        for(int j=-1;j<=1;++j) s.pset(x+j*4,y-6,navy);
    } else if (i==2 || i==6 || i==9) {
        s.fillRect(x-21,y+12,43,4,navy);
        if (i==2) {
            for(int j=0;j<9;++j) s.hline(x-24+j,y+3+j,48-j*2,hex(0x713d4a));
            s.vline(x-5,y-18,22,gold);
            for(int j=0;j<15;++j) s.hline(x-3,y-14+j,1+j,ice);
            for(int j=-2;j<=2;++j) s.hline(x+j*6,y+6,2,gold);
        } else {
            for(int k:{-1,1}) s.roundRect(x+k*10-5,y-12,10,25,blue,c);
            s.roundRect(x-18,y-17,36,7,navy,gold);
            if (i==9) s.fillRect(x-7,y-10,14,23,navy);
            for(int j=0;j<4;++j) s.hline(x-3,y-7+j*5,4+j,c);
        }
    } else if (i==4 || i==10) {
        for (int j=-24;j<=24;++j) {
            int h=1+(24-std::abs(j))/2;
            s.vline(x+j,y-h+wave*std::abs(j)/16,h*2,c);
        }
        s.vline(x,y,30,c);
        oval(s,x,y,6,8,blue);
    } else {
        oval(s,x,y,15,9,i==7?navy:gold);
        for(int j=0;j<9;++j) s.vline(x-12-j,y-j+wave,j*2+1,c);
        oval(s,x+8,y-2,2,2,ice);
        if (i==7) {
            s.vline(x+4,y-17,10,c);
            s.hline(x+4,y-17,11,c);
            oval(s,x+15,y-15,3,3,gold);
        }
    }
}

enum class Page { Title, Dive, Album, Pause, Report };
class Voyage final : public Scene {
    Page page=Page::Title, back=Page::Title;
    Log log;
    Dive d;
    int t=0, index=0, toast=0, fresh=0, previousLimit=0;
    bool rescued=false;
    void finish(Console& c) {
        previousLimit=log.limit();
        rescued=d.oxygen==0;
        fresh=rescued?0:d.scans&~log.found;
        if (!rescued) {
            log.found|=d.scans;
            log.deepest=std::max(log.deepest,d.deepest);
            c.saveData(key,log.encode());
        }
        page=Page::Report;
        c.audio().playMusic(&tide);
        c.audio().play(rescued?sfx::buzz():sfx::loadDone());
    }
public:
    void enter(Console& c) override {
        log.read(c.loadData(key));
        c.audio().playMusic(&tide);
    }
    void update(Console& c) override {
        auto& in=c.input();
        if (page!=Page::Pause && page!=Page::Album) t=(t+1)%100000;
        if (page==Page::Album) {
            if (in.pressed(kB|kSelect)) { page=back; return; }
            if (in.repeat(kRight|kDown)) index=(index+1)%count;
            if (in.repeat(kLeft|kUp)) index=(index+count-1)%count;
            return;
        }
        if (in.pressed(kSelect)) { back=page; page=Page::Album; return; }
        if (page==Page::Title || page==Page::Report) {
            if (in.pressed(kB)) {
                if (page==Page::Title) c.goToMenu();
                else page=Page::Title;
            } else if (in.pressed(kA|kStart)) {
                d={}; toast=0; page=Page::Dive;
                c.audio().play(sfx::confirm());
            }
            return;
        }
        if (in.pressed(kStart)) {
            page=page==Page::Pause?Page::Dive:Page::Pause;
            return;
        }
        if (page==Page::Pause) return;
        if (toast) --toast;
        if (d.near()!=index) toast=0;
        if (in.pressed(kR) && d.deepest) { d.returning=true; toast=0; }
        if (!d.returning && in.pressed(kB) && d.battery>0) d.light=!d.light;
        if (in.held(kA) && !d.returning) {
            int i=d.near();
            if (d.scan(i)) {
                index=i; toast=72;
                c.audio().play({{0,{0,659,880,.14f,.26f,Wave::Pulse25}},
                                {7,{1,1318,0,.25f,.21f,Wave::Pulse12}}});
            } else if (in.pressed(kA)) c.audio().play(sfx::buzz());
        }
        if (d.tick(in.held(kRight)-in.held(kLeft),in.held(kDown)-in.held(kUp),log.limit())) {
            finish(c); return;
        }
        c.audio().playMusic(d.depth>545?&below:&tide);
    }

    void draw(Console&,Screen& s) override {
        char b[80];
        if (page==Page::Title) {
            sea(s,250,t);
            center(s,24,"OCEAN  /  RESEARCH",aqua);
            center(s,45,"ABYSS",ice,5);
            center(s,95,"しんかい たんさ",gold);
            whale(s,129,150+int(5*std::sin(t*.02)),t,aqua);
            sub(s,49,199,true,true,t);
            s.roundRect(16,219,208,55,navy,blue);
            std::snprintf(b,sizeof b,"LOG %02d/12    MAX %04dm",log.size(),log.deepest);
            center(s,227,b,aqua);
            center(s,243,"A もぐる   SELECT ずかん");
            center(s,259,"B メニュー",gold);
            return;
        }
        if (page==Page::Album) {
            sea(s,sites[index].depth,t);
            bool known=log.found&(1<<index);
            std::snprintf(b,sizeof b,"←  LOG %02d / 12  →",index+1);
            center(s,24,b);
            if (known) specimen(s,index,125,116,t);
            else center(s,102,"?",aqua,4);
            s.roundRect(8,178,224,98,navy,blue);
            center(s,188,known?sites[index].name:"みはっけん",gold);
            std::snprintf(b,sizeof b,"%04dm    LIGHT %s",sites[index].depth,sites[index].dark?"OFF":"ON");
            center(s,207,b,aqua);
            center(s,229,known?sites[index].note:"きろくして うえに もどろう");
            center(s,254,"B もどる",blue);
            return;
        }
        if (page==Page::Report) {
            sea(s,0,t);
            center(s,35,rescued?"RESCUED":log.found==all?"COMPLETE":"SURFACED",ice,2);
            s.roundRect(10,114,220,161,navy,aqua);
            std::snprintf(b,sizeof b,"%04dm   NEW %02d   LOG %02d/12",d.deepest,std::popcount(unsigned(fresh)),log.size());
            center(s,130,b,gold);
            center(s,155,rescued?"O2ぎれ！ こんかいの きろくは ロスト":
                log.limit()>previousLimit?"せんすいていを きょうかした！":
                log.found==all?"うみの うたが よみがえった。":"きろくを ほぞんしたよ",aqua);
            std::snprintf(b,sizeof b,"DEPTH LIMIT  %04dm",log.limit());
            center(s,178,b);
            if (!rescued && log.size()<7) {
                std::snprintf(b,sizeof b,"あと %dしゅで きょうか",(log.size()<3?3:7)-log.size());
                center(s,199,b,gold);
            }
            center(s,219,"A もういちど   SELECT ずかん");
            center(s,245,"B タイトル",blue);
            return;
        }
        sea(s,d.depth,t);
        for (int i=0;i<count;++i) {
            auto& e=sites[i];
            int y=140+e.depth-d.depth;
            if (y<-32 || y>320) continue;
            int x=e.x;
            if (d.light!=e.dark) specimen(s,i,x,y,t);
            else {
                glow(s,x,y,12,blue);
                s.text(x-4,y-4,"?",aqua);
            }
            if ((log.found|d.scans)&(1<<i)) s.text(x-4,y-31,"★",gold);
            if (d.near()==i) {
                Color c=d.ready(i)?aqua:gold;
                for(int k:{-1,1}) for(int j:{-1,1}) {
                    s.hline(x+k*23-(k>0?6:0),y+j*23,7,c);
                    s.vline(x+k*23,y+j*23-(j>0?6:0),7,c);
                }
            }
        }
        sub(s,d.x,140,d.right,d.light,t);
        s.fillRect(0,0,240,37,navy);
        std::snprintf(b,sizeof b,"%04dm  /  %04dm    LOG %02d",d.depth,log.limit(),std::popcount(unsigned(log.found|d.scans)));
        center(s,5,b);
        s.text(8,21,"O2",aqua);
        s.text(122,21,"BAT",gold);
        s.fillRect(31,22,80,6,blue);
        s.fillRect(153,22,80,6,blue);
        s.fillRect(31,22,d.oxygen/45,6,d.oxygen<600?gold:aqua);
        s.fillRect(153,22,d.battery*80/2100,6,gold);
        s.roundRect(4,235,232,49,navy,blue);
        int i=d.near();
        const char* tip="↓ もぐる   A しらべる";
        if (!d.deepest) tip="↓ もぐる  A ながおしで かんそく";
        else if (d.returning) tip="ふじょうちゅう...";
        else if (d.oxygen<600) tip="O2！ R で いそいで もどる";
        else if (toast) tip=sites[index].name;
        else if (i>=0) {
            if (d.scans&(1<<i)) tip="きろくずみ！";
            else if (!d.close(i)) tip=std::abs(d.dx(i))>30?(d.dx(i)>0?"→ みぎへ":"← ひだりへ"):
                (sites[i].depth>d.depth?"↓ したへ":"↑ うえへ");
            else if (d.ready(i)) tip="A で スキャン！";
            else tip=d.light?"B で ライトを けそう":d.battery?"B で ライトを つけよう":"でんちぎれ R で もどる";
        } else if (d.depth==log.limit()) tip=log.size()<3?"3しゅ もちかえると きょうか":log.size()<7?"7しゅ もちかえると きょうか":"R で もどろう";
        else {
            for(int j=0;j<count;++j) if (sites[j].depth>d.depth && sites[j].depth<=log.limit()) {
                std::snprintf(b,sizeof b,"↓ %04dm   %s",sites[j].depth,sites[j].x>d.x?"→":"←");
                tip=b; break;
            }
        }
        center(s,244,tip,gold);
        center(s,264,d.light?"B ライト OFF   R きかん":"B ライト ON    R きかん",aqua);
        if (page==Page::Pause) {
            s.roundRect(13,83,214,123,navy,aqua);
            center(s,97,"PAUSE",ice,2);
            center(s,126,"↓ もぐる  ↑ うかぶ");
            center(s,143,"A かんそく  B ライト");
            center(s,160,"R きかんして ほぞん",gold);
            center(s,183,"START つづける",aqua);
        }
    }
};

class Cart final:public Cartridge {
    std::string_view title() const override { return "ABYSS"; }
    std::string_view description() const override { return "しんかいの ひかりを おって\nA:きどう"; }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Voyage>(); }
    const Sprite& label() const override {
        static auto sp=Sprite::fromArt({
            "11111111111111111111111111","11111112211111111111111111",
            "11111223322111111111111111","11133333333311111111111111",
            "11443333222224444111111111","11133333333311111111111111",
            "00001111111000000000200000","00000000000000000000000000",
            "02000000012222222222100000","02200012222222222222221000",
            "00222222222222222242222000","02200000012222222222100000",
            "02000000000022000000000000"},{navy,blue,aqua,gold,ice});
        return sp;
    }
};
std::unique_ptr<Cartridge> make(){return std::make_unique<Cart>();}
URI_REGISTER_CARTRIDGE(30,"abyss",make);
}
}
