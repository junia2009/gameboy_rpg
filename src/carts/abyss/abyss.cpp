#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "waters.h"
#include "tides.h"
#include "canopy.h"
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

const Song abyssal{76,true,{
    "@1 v6 q7 o5 l8 a4 r e g4 e d | c4 e g a2 | b4 a g e d c4 | d e g4 a2",
    "@5 v10 o2 l2 a e f c g d a e"}};
const Song echo{93,true,{
    "@1 v6 q6 o5 l8 a r e a b4 r4 | g r e g a4 e4 | d f a >c <b4 g4 | a4 e d c2",
    "@5 v9 o2 l2 a e g d f c e a"}};
const Song homeward{82,true,{
    "@1 v6 q7 o5 l8 c e g >c <b4 g4 | a g e d c2 | f a >c e d4 c4 | <g e d e c2",
    "@5 v8 o2 l2 c g a e f c g c"}};
enum class Page { Dawn, Title, Dive, Album, Pause, Dock, Report, Notes };
class Voyage final : public Scene {
    Page page=Page::Title, back=Page::Title;
    Log log;
    Dive d;
    Survey survey;
    Laboratory lab;
    Forest forest;
    Canopy canopy;
    int ending=0;
    void launch(bool direct) {
        d.launch(log);
        lab=Laboratory{log.lab};
        forest=Forest{log.forest};
        canopy=Canopy{log.roots};
        survey=Survey{direct?3:log.phase};
        toast=0;
        page=Page::Dive;
        if(direct) {
            d.x=100;
            d.depth=d.deepest=540;
            lab.room=2; lab.x=190;
            forest.x=698;
            forest.y=180;
            canopy.enter();
        }
    }
    bool dockable() const {
        return survey.phase==3 && survey.close(d) && !d.returning && (survey.done || (log.tides&8));
    }
    int entry=0, track=-1, last=0, slot=0, t=0, index=0, toast=0, fresh=0, previousLimit=0;
    bool rescued=false;
    void finish(Console& c) {
        previousLimit=log.limit();
        rescued=d.oxygen==0;
        bool finale=!rescued && canopy.roots==3 && canopy.visited;
        fresh=rescued?0:d.scans&~log.found;
        if (!rescued) {
            fresh|=(d.rare&~log.rare)<<count;
            int before=log.forecasts();
            if(survey.done) log.tides|=1<<survey.phase;
            log.phase=before!=log.forecasts()?3:(survey.phase+1)%log.forecasts();
            log.lab=lab.stage;
            log.forest=forest.found;
            log.roots=canopy.roots;
            if(log.lab && log.forest<3 && survey.phase==3) log.phase=3;
            log.notes=d.notes;
            log.rare|=d.rare;
            log.found|=d.scans;
            log.pearls|=d.loot;
            log.deepest=std::max(log.deepest,d.deepest);
            c.saveData(key,log.encode());
        }
        ending=0;
        page=finale?Page::Dawn:Page::Report;
        c.audio().playMusic(finale?&homeward:&tide);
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
        if(page==Page::Dawn) {
            ending=(ending<12000?ending+1:340);
            if(in.pressed(kA|kStart|kB)) {
                if(ending<340) ending=340;
                else { page=Page::Report; c.audio().playMusic(&tide); }
            }
            return;
        }
        if (page==Page::Notes) {
            if (in.pressed(kB|kR)) { page=back; return; }
            if (in.repeat(kRight|kDown)) entry=(entry+1)%behaviorCount;
            if (in.repeat(kLeft|kUp)) entry=(entry+behaviorCount-1)%behaviorCount;
            return;
        }
        if (page==Page::Dock) {
            if (in.pressed(kB|kL)) { page=back; return; }
            if (in.repeat(kDown)) slot=(slot+1)%3;
            if (in.repeat(kUp)) slot=(slot+2)%3;
            if (in.pressed(kA)) {
                if (log.buy(slot)) { c.saveData(key,log.encode()); c.audio().play(sfx::loadDone()); }
                else c.audio().play(sfx::buzz());
            }
            return;
        }
        if (page==Page::Album) {
            if (in.pressed(kB|kSelect)) { page=back; return; }
            if (index>=count && in.pressed(kA)) {
                track=track==index-count?-1:index-count;
                c.audio().play(sfx::confirm());
                page=back;
                return;
            }
            if (in.pressed(kL|kR)) index=(index+count)%(count+mysteryCount);
            if (in.repeat(kRight|kDown)) index=(index+1)%(count+mysteryCount);
            if (in.repeat(kLeft|kUp)) index=(index+count+mysteryCount-1)%(count+mysteryCount);
            return;
        }
        if(page==Page::Dive && canopy.inside) {
            if(canopy.book) {
                if(in.pressed(kB|kSelect)) canopy.book=false;
                else if(in.pressed(kLeft|kRight)) canopy.entry=(canopy.entry+(in.pressed(kLeft)?2:1))%3;
                return;
            }
            if(in.pressed(kSelect)) {
                canopy.book=true;
                canopy.entry=std::max(0,canopy.roots-1);
                return;
            }
            if(in.pressed(kStart|kR)) {
                canopy.inside=false;
                d.returning=in.pressed(kR);
                forest.inside=!d.returning;
                c.audio().playMusic(d.returning?&tide:&abyssal);
                return;
            }
            if(in.pressed(kB) && d.battery>0) d.light=!d.light;
            if(d.light && --d.battery<=0) d.light=false;
            if(--d.oxygen<=0) { canopy.inside=false; finish(c); return; }
            int result=canopy.step(in,d.light);
            if(result) c.audio().play(result==1?sfx::confirm():sfx::loadDone());
            return;
        }
        if(page==Page::Dive && forest.inside) {
            if(forest.book) {
                if(in.pressed(kSelect|kB)) forest.book=false;
                else if(in.pressed(kLeft|kRight)) forest.entry=(forest.entry+(in.pressed(kLeft)?2:1))%3;
                return;
            }
            if(forest.found==3 && forest.near(2) && in.pressed(kL)) {
                forest.inside=false;
                canopy.enter();
                c.audio().playMusic(&echo);
                return;
            }
            if(in.pressed(kSelect)) {
                forest.book=true;
                forest.entry=std::max(0,forest.found-1);
                return;
            }
            if(in.pressed(kStart|kR)) {
                forest.inside=false;
                d.returning=in.pressed(kR);
                lab.inside=!d.returning;
                c.audio().playMusic(d.returning?&tide:&echo);
                return;
            }
            if(in.pressed(kB) && d.battery>0) d.light=!d.light;
            if(d.light && --d.battery<=0) d.light=false;
            if(--d.oxygen<=0) { forest.inside=false; finish(c); return; }
            int result=forest.step(in,d.light);
            if(result==4) c.audio().play({{0,{0,330,660,.35f,.25f,Wave::Pulse25}}});
            else if(result) c.audio().play(result==5?sfx::buzz():sfx::loadDone());
            return;
        }
        if(page==Page::Dive && lab.inside) {
            if(lab.hatch() && in.pressed(kDown)) {
                lab.inside=false;
                forest.enter();
                c.audio().playMusic(&abyssal);
                return;
            }
            if(in.pressed(kStart|kR)) {
                lab.inside=false;
                d.returning=in.pressed(kR);
                c.audio().playMusic(&tide);
                return;
            }
            if(!lab.reading && !lab.tuning) {
                if(in.pressed(kB) && d.battery>0) d.light=!d.light;
                if(d.light && --d.battery<=0) d.light=false;
                if(--d.oxygen<=0) { lab.inside=false; finish(c); return; }
            }
            if(lab.tuning && lab.reply && lab.reply%25==0) {
                constexpr float melody[]={784,523,659,784};
                float hz=melody[(100-lab.reply)/25];
                c.audio().play({{0,{0,hz,hz,.31f,.2f,Wave::Pulse25}}});
            }
            int result=lab.step(in,d.light);
            if(result) c.audio().play(result<0?sfx::buzz():result==2?sfx::loadDone():sfx::confirm());
            return;
        }
        if (in.pressed(kSelect)) { back=page; page=Page::Album; return; }
        if (page==Page::Title || page==Page::Report) {
            if(log.forest==3 && in.pressed(kUp)) {
                launch(true);
                c.audio().playMusic(&echo);
                return;
            }
            if(in.pressed(kLeft|kRight)) {
                log.phase=(log.phase+log.forecasts()+(in.pressed(kRight)?1:-1))%log.forecasts();
                c.audio().play(sfx::confirm());
            }
            if (in.pressed(kR)) { back=page; page=Page::Notes; return; }
            if (in.pressed(kL)) { back=page; page=Page::Dock; return; }
            if (in.pressed(kB)) {
                if (page==Page::Title) c.goToMenu();
                else page=Page::Title;
            } else if (in.pressed(kA|kStart)) {
                launch(false);
                c.audio().play(sfx::confirm());
            }
            return;
        }
        if (d.cave.id>=0) {
            if(in.pressed(kStart|kR)) {
                d.cave={};
                if(in.pressed(kR)) d.returning=true;
                c.audio().playMusic(d.depth>1860?&abyssal:d.depth>545?&below:&tide);
                return;
            }
            if(in.pressed(kB) && d.battery>0) d.light=!d.light;
            if(d.light && --d.battery<=0) d.light=false;
            if(--d.oxygen<=0) { d.cave={}; finish(c); return; }
            bool call=in.pressed(kL);
            if(call) c.audio().play({{0,{0,880,330,.23f,.18f,Wave::Pulse25}}});
            if(d.cave.step(in.held(kRight)-in.held(kLeft),in.held(kDown)-in.held(kUp),
                           d.light,call,in.held(kA),d.notes)) {
                entry=d.cave.subject();
                c.audio().play(sfx::loadDone());
            }
            return;
        }
        if (in.pressed(kStart)) {
            page=page==Page::Pause?Page::Dive:Page::Pause;
            return;
        }
        if (page==Page::Pause) return;
        if(dockable() && in.pressed(kL)) {
            lab.enter();
            d.ping=d.focus=toast=0;
            c.audio().playMusic(&echo);
            c.audio().play(sfx::confirm());
            return;
        }
        if (toast) --toast;
        if (last<count && d.near()!=last) toast=0;
        if (in.pressed(kR) && d.deepest) { d.returning=true; toast=0; }
        if (in.pressed(kB)) d.toggle();
        int gate=Cavern::mouth(d.x,d.depth);
        if (gate>=0 && !d.returning && in.pressed(kL)) {
            d.cave={}; d.cave.id=gate;
            toast=d.focus=d.ping=0;
            c.audio().playMusic(&echo);
            return;
        }
        bool ping=in.pressed(kL) && d.sonar();
        if(survey.step(d,in.held(kA),ping)) c.audio().play(sfx::loadDone());
        if (ping) {
            if (d.song==540) c.audio().play({{0,{1,262,330,.5f,.36f,Wave::Triangle}},
                {24,{1,392,440,.5f,.36f,Wave::Triangle}},{24,{1,523,262,1.f,.45f,Wave::Triangle}}});
            else c.audio().play({{0,{0,980,410,.31f,.19f,Wave::Pulse12}}});
        }
        int observed=d.observe(in.held(kA));
        if (observed>=0) {
            last=index=observed;
            if(observed>=count && observed-count==track) track=-1;
            toast=observed>=count?115:80;
            c.audio().play({{0,{0,659,880,.14f,.26f,Wave::Pulse25}},
                            {7,{1,1318,0,.25f,.21f,Wave::Pulse12}}});
        }
        if (d.tick(in.held(kRight)-in.held(kLeft),in.held(kDown)-in.held(kUp),log.limit())) {
            finish(c); return;
        }
        if (d.warning==1 || d.warning==19) c.audio().play(sfx::buzz());
        if (d.shine==75) { toast=0; c.audio().play(sfx::confirm()); }
        if (!d.returning && d.newSignal)
            c.audio().play({{0,{0,440,660,.17f,.22f,Wave::Pulse25}},
                            {6,{1,880,1320,.33f,.2f,Wave::Pulse12}}});
        c.audio().playMusic(d.depth>1860?&abyssal:d.depth>545?&below:&tide);
    }

    void draw(Console&,Screen& s) override {
        char b[80];
        if (page==Page::Notes) {
            sea(s,900,t);
            bool saved=log.notes&(1<<entry);
            std::snprintf(b,sizeof b,"←  FIELD NOTES   %d / 6  →",entry+1);
            center(s,18,b,aqua);
            center(s,46,caves[entry/2].name,gold);
            if(saved) behavior(s,entry,120,114,t,true);
            else center(s,90,"?",ice,4);
            s.roundRect(6,166,228,108,navy,blue);
            center(s,179,saved?scenes[entry].name:"みかんそく",gold);
            center(s,200,saved?scenes[entry].detail:scenes[entry].action);
            std::snprintf(b,sizeof b,"%dm  %s",caves[entry/2].y,entry%2?"おく":"いりぐち");
            center(s,221,b,aqua);
            center(s,251,"← → えらぶ    B もどる",ice);
            return;
        }
        if (page==Page::Dock) { sea(s,390,t); equipment(s,log,slot); return; }
        if(page==Page::Dawn) { Canopy::dawn(s,ending); return; }
        if (page==Page::Title) {
            sea(s,250,t,0,log.phase);
            auto& f=tides[log.phase];
            bool saved=log.tides&(1<<log.phase);
            std::snprintf(b,sizeof b,"←  %s  %dm  %s  →",f.time,f.y,f.name);
            center(s,14,b,f.color);
            center(s,36,"ABYSS",ice,5);
            if(log.phase==3 && saved) {
                if(log.lab==3) std::snprintf(b,sizeof b,"ラボの おく ↓ さかさのもり %d/3",log.forest);
                else std::snprintf(b,sizeof b,"L ラボに はいる   LOG %d/3",log.lab);
                center(s,86,b,ice);
            } else center(s,86,saved?f.record:f.hint,ice);
            Survey{log.phase}.paint(s,120,148,t,true,saved?240:0);
            std::snprintf(b,sizeof b,"%s TIDES %d/4    %s",saved?"★":"?",std::popcount(unsigned(log.tides)),track<0?"SELECT ずかん":"ついせきちゅう");
            if(log.forest==3) std::snprintf(b,sizeof b,"↑ しまがめの もり  %d/3 %s",log.roots,log.roots==3?"★":"");
            center(s,201,b,f.color);
            s.roundRect(16,219,208,55,navy,blue);
            std::snprintf(b,sizeof b,"LOG %02d/24    MAX %04dm",log.total(),log.deepest);
            center(s,227,b,aqua);
            center(s,243,"A もぐる   SELECT ずかん");
            center(s,259,"L そうび  R せいたい  B もどる",gold);
            return;
        }
        if (page==Page::Album) {
            bool rare=index>=count;
            int id=rare?index-count:index;
            auto e=sites[id];
            auto m=mysteries[id];
            bool known=(rare?log.rare:log.found)&(1<<id);
            bool pending=(back==Page::Dive || back==Page::Pause) && ((rare?d.rare:d.scans)&(1<<id));
            sea(s,rare?m.y:e.depth,t);
            std::snprintf(b,sizeof b,"←  %s %02d / 12  →",rare?"UNKNOWN":"LOG",id+1);
            s.roundRect(31,15,178,20,navy,blue);
            center(s,21,b,rare?lilac:aqua);
            if (known || pending) {
                if(rare) animal(s,id,124,108,t);
                else specimen(s,id,125,111,t);
            } else center(s,91,"?",aqua,4);
            s.roundRect(6,169,228,113,navy,blue);
            center(s,180,known||pending?(rare?m.name:e.name):"みはっけん",gold);
            if(!rare) std::snprintf(b,sizeof b,"%04dm    LIGHT %s",e.depth,e.dark?"OFF":"ON");
            else if(known || pending) std::snprintf(b,sizeof b,"%04dm   %s",m.y,pending&&!known?"NEW":"RECORDED");
            else std::snprintf(b,sizeof b,"%s",m.y>log.limit()?"もっと ふかくへ":"むらさきの わを さがそう");
            center(s,198,b,aqua);
            center(s,216,known||pending?(rare?m.note:e.note):rare?m.clue:"きろくして うえに もどろう");
            center(s,238,pending&&!known?"きかんして ほぞん":"L/R ずかん きりかえ",lilac);
            center(s,261,rare?(track==id?"A ついせき OFF   B もどる":"A ついせき ON   B もどる"):"← → えらぶ   B もどる",ice);
            return;
        }
        if (page==Page::Report) {
            sea(s,0,t,0,log.phase);
            center(s,35,rescued?"RESCUED":log.complete()?"COMPLETE":"SURFACED",ice,2);
            auto& f=tides[log.phase];
            if(!rescued && log.forest==3) {
                std::snprintf(b,sizeof b,"↑ しまがめの もり %d/3 %s",log.roots,log.roots==3?"★":"");
                center(s,68,b,ice);
            } else if(!rescued && lab.stage==3 && survey.phase==3) {
                std::snprintf(b,sizeof b,"さかさのもり %d/3   %s",log.forest,log.forest?"ほぞんしたよ":"ラボの おくへ");
                center(s,68,b,ice);
            } else if(!rescued && lab.stage && survey.phase==3) {
                std::snprintf(b,sizeof b,"LAB LOG %d/3   %s",lab.stage,lab.stage==3?"うみに かえった！":"ほぞんしたよ");
                center(s,68,b,ice);
            } else if(!rescued && survey.done) center(s,68,survey.event().record,ice);
            std::snprintf(b,sizeof b,"← %s %dm %s →",f.time,f.y,f.name);
            s.roundRect(7,84,226,21,navy,f.color);
            center(s,91,b,f.color);
            s.roundRect(10,114,220,161,navy,aqua);
            std::snprintf(b,sizeof b,"%04dm   NEW %02d   LOG %02d/24",d.deepest,std::popcount(unsigned(fresh)),log.total());
            center(s,130,b,gold);
            center(s,155,rescued?"O2ぎれ！ こんかいの きろくは ロスト":
                log.limit()==trench && previousLimit<trench?"かいこうへの みちが ひらいた！":
                log.limit()>previousLimit?"せんすいていを きょうかした！":
                log.complete()?"うみの うたが よみがえった。":"きろくを ほぞんしたよ",aqua);
            std::snprintf(b,sizeof b,"DEPTH LIMIT  %04dm",log.limit());
            center(s,178,b);
            if (!rescued && log.size()<7) {
                std::snprintf(b,sizeof b,"あと %dしゅで きょうか",(log.size()<3?3:7)-log.size());
                center(s,199,b,gold);
            }
            if (!rescued && log.size()>=7 && log.limit()<trench)
                center(s,199,"かいこうへ くじら + みちの4しゅ",lilac);
            std::snprintf(b,sizeof b,"R せいたいノート  %d/6",std::popcount(unsigned(log.notes)));
            center(s,220,b,aqua);
            std::snprintf(b,sizeof b,"A もぐる L そうび(%d) B もどる",log.cash());
            center(s,245,b,gold);
            return;
        }
        if(canopy.inside) { canopy.draw(s,d); return; }
        if(forest.inside) { forest.draw(s,d); return; }
        if(lab.inside) { lab.draw(s,d,t); return; }
        if (d.cave.id>=0) { cavernView(s,d); return; }
        if (d.returning) {
            sea(s,d.depth,t,0,survey.phase);
            sub(s,120,140,true,false,t);
            center(s,89,"ASCENT",aqua,2);
            std::snprintf(b,sizeof b,"%04dm",d.depth);
            center(s,175,b);
            return;
        }
        waters(s,d,survey.phase);
        int sx=survey.x(d.clock)-d.camera(), sy=140+survey.event().y-d.depth;
        if(sy>-50 && sy<355) survey.paint(s,sx,sy,d.clock,!d.light,lab.stage==3?240:survey.call);
        int px=d.x-d.camera();
        for (int i=0;i<count;++i) {
            auto& e=sites[i];
            int y=140+e.depth-d.depth;
            if (y<-32 || y>320) continue;
            int x=d.targetX(i)-d.camera();
            if (d.visible(i)) {
                if (i==11 && d.song>450) {
                    int delta=d.song-450;
                    x-=delta*delta/40;
                    glow(s,x,y,44,aqua);
                }
                specimen(s,i,x,y,t);
            }
            else {
                glow(s,x,y,12,blue);
                if (d.ping || d.near()==i) s.text(x-4,y-4,"?",aqua);
            }
            if ((log.found|d.scans)&(1<<i)) s.text(x-4,y-31,"★",gold);
            if (d.near()==i && !(i==11 && d.song>450)) {
                Color c=d.ready(i)?aqua:gold;
                for(int k:{-1,1}) for(int j:{-1,1}) {
                    s.hline(x+k*23-(k>0?6:0),y+j*23,7,c);
                    s.vline(x+k*23,y+j*23-(j>0?6:0),7,c);
                }
            }
        }
        if(lab.stage==3 && survey.phase==3 && std::abs(sy-140)<140)
            hatchling(s,sx+64+int(34*std::sin(t*.025)),sy-64,t);
        tracks(s,d,log.limit());
        shoal(s,d);
        sub(s,px,140,d.right,d.light,t);
        if (d.focus || d.trace.focus) {
            s.fillRect(px-16,155,32,5,navy);
            s.fillRect(px-15,156,d.focus+d.trace.focus,3,aqua);
        }
        if(survey.progress) s.fillRect(px-15,164,survey.progress,3,survey.event().color);
        if (track>=0 && d.trace.id!=track) {
            const auto& m=mysteries[track];
            int dx=m.x-d.x,dy=m.y-d.depth;
            const char* arrow=std::abs(dx)>std::abs(dy)?(dx>0?"→":"←"):(dy>0?"↓":"↑");
            std::snprintf(b,sizeof b,"?%02d %s",track+1,m.y>log.limit()?"LOCK":arrow);
            s.roundRect(83,39,74,16,navy,lilac);
            center(s,43,b,lilac);
        }
        if(!dockable() && !d.warning && !toast && track<0 && !d.ping && !d.contact() && (!survey.done || survey.flash)) {
            auto& f=survey.event();
            if(survey.flash) std::snprintf(b,sizeof b,"★ %s   R きかんで ほぞん",survey.phase==3?"ソラヘビ":f.name);
            else if(survey.close(d)) std::snprintf(b,sizeof b,"%s",survey.ready(d)?"★ A ながおしで きろく":survey.call?"なにかが くる...":f.hint);
            else std::snprintf(b,sizeof b,"%s %dm %s %s",f.name,f.y,std::abs(sx-px)>54?(sx>px?"→":"←"):"",std::abs(sy-140)>38?(sy>140?"↓":"↑"):"");
            s.roundRect(12,40,216,17,navy,f.color);
            center(s,45,b,f.color);
        }
        if (d.ping && !d.song && !d.contact()) chart(s,d,log.limit(),px<120?172:8,42,10);
        if (toast && last>=count && !d.warning && d.oxygen>=600) {
            int id=last-count;
            // Field sketch above the vehicle, without blocking the pilot's view.
            s.roundRect(7,58,226,61,navy,lilac);
            s.text(20,70,(log.rare&(1<<id))?"SIGHTING":"NEW SPECIES",aqua);
            s.text(20,91,mysteries[id].name,ice);
            if (id!=mysteryCount-1) animal(s,id,179,89,t);
            else s.text(153,83,"★ 12/12",gold);
        }
        if (d.warning) {
            int size=d.warning*170/36;
            s.fillRect(32,218,176,12,navy);
            s.fillRect(35,221,size,6,red);
            s.rect(1,38,238,196,red);
        }
        if (d.hurt>110) s.blendRect(0,37,240,198,red,(d.hurt-110)/4);
        s.fillRect(0,0,240,37,navy);
        std::snprintf(b,sizeof b,"%04dm  /  %04dm    LOG %02d",d.depth,log.limit(),std::popcount(unsigned(log.found|d.scans))+std::popcount(unsigned(log.rare|d.rare)));
        center(s,5,b);
        s.text(8,21,"O2",aqua);
        s.text(122,21,"BAT",gold);
        s.fillRect(31,22,80,6,blue);
        s.fillRect(153,22,80,6,blue);
        s.fillRect(31,22,80*d.oxygen/d.airMax,6,d.oxygen<600?gold:aqua);
        s.fillRect(153,22,d.battery*80/d.powerMax,6,gold);
        s.roundRect(4,235,232,49,navy,blue);
        int i=d.near();
        int gate=Cavern::mouth(d.x,d.depth),band=Cavern::school(d.depth);
        const char* tip="L ソナーで はんのうを さがす";
        if (d.warning) tip="！ サメだ  B で けして！";
        else if (d.hurt>80) tip="かまれた！ O2 -8びょう";
        else if (d.oxygen<600) tip="O2！ R で いそいで もどる";
        else if (dockable()) tip="L で かいていラボに はいる";
        else if (survey.flash) tip="R で きかんして きろくを ほぞん";
        else if (track<0 && !survey.done && survey.close(d) && !d.contact() && !d.focus)
            tip=survey.phase==3 && survey.call?"ラボの しんごうに はんのう！":survey.event().name;
        else if (gate>=0) tip="L で どうくつに はいる";
        else if (d.focus || d.trace.focus) tip="かんそくちゅう... A を おしたまま";
        else if (toast && last>=count) tip="R で きかんして きろくを ほぞん";
        else if (toast && (relics&(1<<last))) {
            std::snprintf(b,sizeof b,"うたの かけら  %d / 3",std::popcount(unsigned((log.found|d.scans)&relics)));
            tip=b;
        }
        else if (toast) tip=sites[last].name;
        else if (d.trace.id>=0 && !(d.rare&(1<<d.trace.id))) {
            if(d.contact()) tip=d.inRange()?"A ながおしで しんしゅを きろく":
                std::abs(d.traceX()-d.x)>28?(d.traceX()>d.x?"→ ちかづこう":"← ちかづこう"):
                (mysteries[d.trace.id].y>d.depth?"↓ ちかづこう":"↑ ちかづこう");
            else if(!d.battery && mysteries[d.trace.id].habit==Beacon) tip="でんちぎれ R で もどる";
            else tip=d.trace.hint(d.rare|log.rare,d.light,d.ping<=85);
        }
        else if (d.blocked) tip="いわだなを よこに まわりこもう";
        else if (!d.deepest) tip="↓ もぐる  A ながおしで かんそく";
        else if (i>=0 && !(d.scans&(1<<i))) {
            if (!d.close(i)) tip=std::abs(d.targetX(i)-d.x)>30?(d.targetX(i)>d.x?"→ みぎへ":"← ひだりへ"):
                (sites[i].depth>d.depth?"↓ したへ":"↑ うえへ");
            else if (i==11 && d.song>450) tip="なにかが ちかづいてくる...";
            else if (i==11 && !d.hasSong()) tip="ふね・もん・せきひを しらべよう";
            else if (i==11 && !d.light && !d.song) tip="L で くじらの うたを ならそう";
            else if (d.ready(i)) tip="A ながおしで かんそく";
            else tip=d.light?"B で ライトを けそう":d.battery?"B で ライトを つけよう":"でんちぎれ R で もどる";
        } else if (band>=0 && ((d.notes>>(2*band))&3)!=3)
            tip=caves[band].x>d.x?"きんの むれを おって →":"← きんの むれを おって";
        else if (d.shine) tip="しんじゅ +1   きかんして そうびへ";
        else if (track>=0 && mysteries[track].y>log.limit()) tip="ふかさが たりない きろくを ふやそう";
        else if (d.depth==log.limit()) tip=log.size()<3?"3しゅ もちかえると きょうか":log.size()<7?"7しゅ もちかえると きょうか":"R で もどろう";
        else if (log.size()<7 && std::popcount(unsigned(log.found|d.scans))>=(log.size()<3?3:7))
            tip="R で きかん！ もっと ふかくへ";
        else if (d.ping) tip="むらさきの わに みちの はんのう";
        else if (d.depth>1860) tip="かいこう  L で はんのうを さがす";
        else if (d.depth<158 && d.x>343 && !((d.rare|log.rare)&1)) tip=d.x<456?"→ むらさきの あわを おって":"← むらさきの あわを おって";
        else if (d.depth<160 && d.x>205 && !((d.loot|log.pearls)&1))
            tip=d.x<338?"← くらげ     しんじゅ →":"きんの ひかりに ふれてみよう";
        else if (d.depth<160 && !((d.scans|log.found)&2)) tip="ひだりの くらげは くらやみが すき";
        else if (d.depth>=1740) tip=d.hasSong()?"ライトを けして L で うたう":"3つの いせきを しらべよう";
        center(s,244,tip,d.warning?red:gold);
        std::snprintf(b,sizeof b,"B %s   L ソナー   R きかん",d.light?"OFF":"ON");
        center(s,264,(gate>=0 || dockable())?"L はいる   R きかん":b,aqua);
        if (page==Page::Pause) {
            s.fillRect(0,0,240,288,navy);
            chart(s,d,log.limit(),14,48,9);
            center(s,16,"SONAR",ice,2);
            s.text(98,49,"□ じぶん",ice);
            s.text(98,67,"■ ライト ON",gold);
            s.text(98,85,"■ ライト OFF",aqua);
            s.text(98,103,"- いわだな",blue);
            s.text(98,118,"□ みちの はんのう",lilac);
            std::snprintf(b,sizeof b,"PEARL  %d",std::popcount(unsigned(d.loot)));
            s.text(98,135,b,gold);
            std::snprintf(b,sizeof b,"SONG   %d/3",std::popcount(unsigned((d.known|d.scans)&relics)));
            s.text(98,153,b,aqua);
            s.text(98,183,"A ながおし かんそく",ice);
            s.text(98,202,"B ライト",ice);
            s.text(98,221,"R きかんして ほぞん",ice);
            std::snprintf(b,sizeof b,"UNKNOWN  %02d / 12",std::popcount(unsigned(log.rare|d.rare)));
            center(s,249,b,lilac);
            center(s,269,"START つづける",aqua);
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
