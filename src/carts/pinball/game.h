#pragma once
#include "opening.h"
#include "../../core/console.h"

namespace uri::pin {
constexpr auto title="うりぼうピンボール";
enum Page {Home,Build,Book,Ready,Live,Pause,Intro,Trial,Prize,Over,Help,Story,Legend};
struct Game final:Scene {
    Save save;
    Table table;
    Page page=Home,back=Home;
    int t=0,area=0,menu=0,choice=0,balls=3,points=0,charge=0,guard=0,nudge=0;
    bool bookDetail=false;
    int revealed=-1,sceneFrame=0;
    bool omen() const {return table.harbor && revealed>=0 && rarity(revealed)==3 && !bossNext();}
    static constexpr int revealAt=49,sceneEnd=158;
    int meter=0,target=0,kind=0,progress=0,timer=0,elapsed=0,limit=0,notice=0;
    int chain=0,combo=0,earned=0,launches=0,player=120,delay=0,attempt=0;
    bool releaseA=false,protectedLaunch=true,held=false,rescue=false,won=false,newFriend=false,unlocked=false;
    string note;
    Opening opening;
    void enter(Console& c) override {
        string data=c.loadData(key);
        save.read(data);
        if(c.loadData(storyKey)!="1"){
            opening={0,0,data.empty()};
            page=Story;
        }
    }
    void storyStep(Console& c,bool next,bool skip){
        if(!skip && c.input().pressed(kLeft)){
            opening.line=std::max(0,opening.line-1);
            opening.frame=0;
            return;
        }
        if(!skip){
            auto& p=story[opening.line];
            int frame=++opening.frame;
            if(opening.line==5 && frame<=170 && frame%34==0)c.audio().play(sfx::cursor());
            if(opening.line==3 && frame==54)c.audio().play(sfx::buzz());
            if(!next && frame<p.frames)return;
            opening.frame=0;
            if(++opening.line<int(std::size(story)))return;
        }
        c.saveData(storyKey,"1");
        if(opening.launch && !skip){start();releaseA=c.input().held(kA);}
        else page=Home;
        c.audio().play(sfx::confirm());
    }
    void write(Console& c){save.best=std::max(points,save.best);c.saveData(key,save.pack());}
    void say(string a){note=a;notice=95;}
    void gain(int n){save.stars=std::min(99999,save.stars+n);earned+=n;}
    int rank(int j) const {return save.stage(area,j);}
    int protection() const {return 240+save.skill(0)*120+std::max(0,rank(0)-1)*60;}
    int victoryFruit() const {return (kind==3?8:4)+rank(5);}
    int nextWork() const {
        int best=-1;
        for(int j=0;j<sites;j++){
            if(rank(j)==3 || !save.missing(area,j).empty())continue;
            if(best<0 || save.cost(area,j)<save.cost(area,best))best=j;
        }
        if(best<0)for(int j=0;j<sites;j++)if(rank(j)<3)return j;
        return best<0?11:best;
    }
    void score(int n){
        points=std::min(9999999,points+n*(10+2*save.skill(1)+rank(11))/10);
    }
    int goal() const {return attempt?10:5;}
    int required() const {
        constexpr int goals[]={6,6,3,5,6,6};
        if(kind>=7)return goals[kind-7];
        return kind==3?5:kind==5?6:kind==6?8:3;}
    static int challenge(int id){
        constexpr int games[]={0,1,2,4,5,6,2,0,5};
        constexpr int extra[]={0,1,2,4,5,6};
        int pos=numberOf(id);
        if(rarity(id)==3)return 7+2*(pos/perIsland)+pos%perIsland-34;
        return id<9?games[id]:extra[(numberOf(id)+id/6)%6];
    }
    int sequence(int n) const {return (attempt*7+target+area+n*(1+attempt%2))%3;}
    int danger(int wave) const {return (wave*2+attempt+area+wave/3)%3;}
    int drift() const {return 48+72*danger(elapsed/76);}
    void ready(bool protect=true){
        protectedLaunch=protect;
        int friends=save.local(area);
        int layout=friends<3?friends:attempt%3;
        int lights=table.lights,pearlsOn=table.pearlsOn,treasure=table.treasure;
        bool crab=table.crab;
        int rubble=area==2 && table.layout==layout ? table.broken : 0;
        table={};
        table.layout=layout;table.lights=lights;table.harbor=meter>=goal();
        table.broken=rubble;
        table.pearlsOn=pearlsOn;table.crab=crab;table.treasure=treasure;
        page=Ready;held=releaseA=false;charge=combo=chain=nudge=0;
    }
    void start(){
        points=earned=meter=launches=attempt=0;balls=3;
        table={};revealed=-1;
        if(rank(8)==3)table.crab=true;
        else table.pearlsOn=(1<<rank(8))-1;
        if(save.restored(area)==works)++balls;
        rescue=save.site(area)&1;ready();
    }
    int nextFriend() const {return revealed>=0?revealed:save.encounter(area,save.visit[area].lucky);}
    bool bossNext() const {
        return !save.visit[area].afterBoss && save.local(area)>=3 && (!(save.cleared&(1<<area)) || attempt%4==3);
    }
    void mission(){
        target=nextFriend();
        kind=bossNext()?3:challenge(target);
        auto& h=save.visit[area];
        h.afterBoss=kind==3;
        if(kind!=3){
            save.record(area,target);save.logEvent(area,Meet);
            if(revealed<0)h.lucky=false;
        }
        revealed=-1;
        sceneFrame=0;
        page=kind!=3 && rarity(target)==3?Legend:Intro;meter=0;delay=12;attempt++;
    }
    void beginTrial(){
        page=Trial;player=120;progress=elapsed=delay=0;
        jump=velocity=focus=0;slabs[0]=120;
        if(kind==8)player=-90;
        if(kind==9){player=2;buds=garden();}
        if(kind==10)player=1400;
        if(kind==11)player=0;
        timer=limit=60*((kind==3?16+rank(10):kind==9?30:kind>=7?20:12)+save.skill(2)+(rank(2)?2+rank(2):0));
    }
    void finish(Console& c,bool ok){
        page=Prize;won=ok;delay=22;newFriend=unlocked=false;
        if(ok){
            save.logEvent(area,Win);gain(victoryFruit());score(kind==3?5000:1500);
            if(kind==3){
                unlocked=!(save.cleared&(1<<area));
                save.cleared|=1<<area;
            }else{
                int& level=save.level[target];newFriend=!level;
                level=std::min(3,level+1);
                if(save.pal<0)save.pal=target;
            }
        }else gain(1);
        write(c);c.audio().play(ok?sfx::loadDone():sfx::cancel());
    }
    int cursor() const {return 28+std::abs((elapsed*(3+area))%368-184);}
    int spot() const {return 70+(progress*47+area*17)%100;}
    int fallingX() const {return 35+((elapsed/82)*67+area*41)%170;}
    int fallingY() const {return 54+elapsed%82*2;}
    int hole() const {return (elapsed/65*2+area)%3;}
    int bossX() const {return 120+int(75*std::sin(elapsed*(.032f+area*.009f)));}
    // Legend trials share the normal countdown, rewards and save path.
    int jump=0,velocity=0,focus=0,buds=0,slabs[7]={};
    static constexpr int bloom(int i){return (7<<i>>1)&31;}
    int garden() const {
        constexpr int seeds[]={bloom(1)^bloom(3),bloom(0)^bloom(2)^bloom(4),bloom(0)^bloom(1)^bloom(3)};
        return 31^seeds[progress%3];
    }
    int waveX() const {return 61+(64-elapsed%86)*(3+(elapsed/86)%2);}
    int leap() const {return jump*(46-jump)/8;}
    int moon() const {return int(108*std::sin(elapsed*.018f)+28*std::sin(elapsed*.043f));}
    int skyGate() const {constexpr int heights[]={117,173,99,159,124,181,108};return heights[elapsed/96%7];}
    int heat() const {return 86+int(38*std::sin(elapsed*.021f));}
    int stone() const {return 120+int(88*std::sin(elapsed*(.034f+.004f*progress)));}
    bool legendStep(Console& c,int dir,bool a){
        auto& in=c.input();
        switch(kind){
        case 7:
            if(jump)--jump;
            if(a && !jump)jump=46;
            if(elapsed%86==64){
                if(leap()>=30+12*(elapsed/86%2))return true;
                c.audio().play(sfx::buzz());delay=18;
            }
            break;
        case 8:
            player=std::clamp(player+dir*4,-145,145);
            if(std::abs(player-moon())<=23 && ++focus>=55){focus=0;return true;}
            break;
        case 9:
            if(buds==31 && !delay){buds=garden();player=2;}
            player=std::clamp(player+int(in.pressed(kRight))-int(in.pressed(kLeft)),0,4);
            if(a && !delay){
                buds^=bloom(player);
                if(buds==31){delay=30;return true;}
                c.audio().play(sfx::cursor());
            }
            break;
        case 10:
            if(a)velocity=-38;
            velocity=std::min(38,velocity+2);
            player=std::clamp(player+velocity,640,2140);
            if(player==640 || player==2140)velocity=0;
            if(elapsed%96==80){
                if(std::abs(player/10-skyGate())<=26)return true;
                c.audio().play(sfx::buzz());delay=15;
            }
            break;
        case 11:
            player=std::clamp(player+(in.held(kA)?2:-1),0,172);
            if(std::abs(player-heat())<=18 && ++focus>=60){focus=0;return true;}
            break;
        case 12:
            if(a && !delay){
                delay=19;
                if(std::abs(stone()-slabs[progress])<=32){
                    slabs[progress+1]=stone();return true;
                }
                c.audio().play(sfx::buzz());
            }
            break;
        }
        return false;
    }
    void trial(Console& c) {
        auto& in=c.input();
        bool a=in.pressed(kA);
        int dir=int(in.held(kRight))-int(in.held(kLeft));
        bool hit=false;
        if(kind>=7)hit=legendStep(c,dir,a);
        else if(kind==0){
            if(a && !delay){hit=std::abs(cursor()-spot())<=23;delay=13;}
        }else if(kind==1){
            player=std::clamp(player+dir*4,22,218);
            hit=elapsed%82==71 && std::abs(player-fallingX())<=23;
        }else if(kind==2){
            int k=in.pressed(kLeft)?0:in.pressed(kRight)?2:a?1:-1;
            if(k>=0 && !delay){hit=k==hole();delay=hit?65-elapsed%65:16;}
        }else if(kind==4){
            int button=in.pressed(kLeft)?0:in.pressed(kRight)?2:a?1:-1;
            if(elapsed>=144 && button>=0){
                hit=button==sequence(progress);
                if(!hit){progress=0;elapsed=-1;c.audio().play(sfx::buzz());}
            }
        }else if(kind==5){
            if(a && !delay){
                hit=std::abs(elapsed%60-46)<=10;
                delay=hit?60-elapsed%60:14;
                if(!hit)c.audio().play(sfx::buzz());
            }
        }else if(kind==6){
            if(in.pressed(kLeft))player=std::max(48,player-72);
            if(in.pressed(kRight))player=std::min(192,player+72);
            if(elapsed%76==65){
                hit=player!=drift();
                if(!hit)c.audio().play(sfx::buzz());
            }
        }else{
            player=std::clamp(player+dir*3,18,222);
            if(a && !delay){hit=std::abs(player-bossX())<=25;delay=19;}
        }
        if(hit){++progress;c.audio().play(sfx::confirm());}
        if(progress>=required())return finish(c,true);
        ++elapsed;if(--timer<=0)finish(c,false);
    }
    void update(Console& c) override {
        auto& in=c.input();t=(t+1)%36000;
        if(notice)--notice;
        if(delay)--delay;
        bool a=in.pressed(kA),b=in.pressed(kB),st=in.pressed(kStart);
        int lr=int(in.repeat(kRight))-int(in.repeat(kLeft));
        int ud=int(in.repeat(kDown))-int(in.repeat(kUp));
        if(page==Story)return storyStep(c,a||in.pressed(kRight),st);
        if(page==Home){
            if(in.pressed(kSelect)){opening={};page=Story;notice=0;return;}
            if(lr){
                int i=(area+3+lr)%3;
                if(save.open(i)){area=i;notice=0;}
                else say("3にん あつめて ボスに かとう");
            }
            if(ud){menu=(menu+ud+4)%4;c.audio().play(sfx::cursor());notice=0;}
            if(b){
                int index=0;
                for(auto& cart:c.cartridges()){if(cart->title()==title)break;++index;}
                c.goToMenu(index);return;
            }
            if(a||st){
                notice=0;choice=0;c.audio().play(sfx::confirm());
                if(menu==0)start();
                else if(menu==2){page=Book;choice=area*perIsland;bookDetail=false;}
                else if(menu==1){page=Build;choice=nextWork();}
                else page=Help;
            }
            return;
        }
        if(page==Book){
            if(st || (b && !bookDetail)){page=Home;notice=0;return;}
            if(b){bookDetail=false;notice=0;return;}
            int jump=int(in.pressed(kR))-int(in.pressed(kL));
            int move=jump?jump*9:lr?lr:ud*(bookDetail?9:3);
            if(in.pressed(kSelect))move=perIsland;
            if(move){
                choice=(choice+move+speciesCount)%speciesCount;
                notice=0;c.audio().play(sfx::cursor());
            }
            if(a){
                int id=idAt(choice);
                if(!bookDetail)bookDetail=true;
                else if(save.level[id]){save.pal=id;write(c);say("あいぼうに なった！");}
                else say("まだ なかまに いないよ");
            }
            return;
        }
        if(page==Build || page==Help){
            if(b || st){page=Home;notice=0;return;}
            if(page==Help){if(a)page=Home;return;}
            int jump=int(in.pressed(kR))-int(in.pressed(kL));
            int move=lr?lr:ud*4;
            if(move || jump){
                choice=(choice+move+sites)%sites;
                if(jump)for(int n=0;n<sites;n++){
                    choice=(choice+jump+sites)%sites;
                    if(rank(choice)<3 && save.missing(area,choice).empty() && save.cost(area,choice)<=save.stars)break;
                }
                notice=0;c.audio().play(sfx::cursor());
            }
            if(a){
                if(save.build(area,choice)){
                    write(c);
                    say(save.restored(area)==works?"ふっこう かんりょう！ たま +1":
                        string(projects[area][choice])+" Lv."+to_string(rank(choice))+" かんせい！");
                    c.audio().play(sfx::loadDone());
                }else if(rank(choice)==3)say("さいこう レベル！");
                else if(!save.missing(area,choice).empty())say("じょうけんを たっせいしよう");
                else say("あと ★ "+to_string(save.cost(area,choice)-save.stars)+" あつめよう");
            }
            return;
        }
        if(page==Pause){
            if(b){write(c);page=Home;notice=0;}
            else if(a||st){page=back;held=false;charge=0;}
            return;
        }
        if(page==Over){
            if(b || a){page=Home;notice=0;if(a)menu=1;}
            return;
        }
        if(st){back=page;page=Pause;return;}
        if(page==Legend){
            ++sceneFrame;
            if(sceneFrame==1){
                static const Sfx hush={{0,{2,1600,70,.55f,.24f,Wave::Noise}},
                                       {0,{0,185,42,.67f,.31f,Wave::Triangle}}};
                c.audio().play(hush);
            }
            if(sceneFrame==revealAt){
                static const Sfx burst={{0,{2,120,2800,.27f,.32f,Wave::Noise}},
                    {0,{1,100,32,.46f,.48f,Wave::Triangle}},
                    {6,{0,1940,820,.6f,.25f,Wave::Pulse12}}};
                c.audio().play(burst);
            }
            if(sceneFrame>=sceneEnd || (a && sceneFrame>=18)){
                page=Intro;delay=10;
            }
            return;
        }
        if(page==Intro){
            if(!delay && a)beginTrial();
            else if(!delay && b)ready(false);
            return;
        }
        if(page==Trial){trial(c);return;}
        if(page==Prize){if(a && !delay)ready(false);return;}
        if(page==Ready){
            if(b){write(c);page=Home;return;}
            if(releaseA){releaseA=in.held(kA);return;}
            if(in.held(kA)){held=true;charge=std::min(48,charge+1);}
            else if(held){
                table.v={(launches++%2?-1.f:1.f)*(1.1f+charge*.037f),-6.4f-charge*.046f};
                if(charge==48){table.launcher=1;table.v={};}
                page=Live;guard=protectedLaunch?protection():0;c.audio().play(sfx::confirm());
            }
            return;
        }
        if(guard)--guard;
        if(nudge)--nudge;
        if(chain && !--chain)combo=0;
        if(in.pressed(kUp) && !nudge && !table.travel && !table.waiting && !table.slide && !table.mouth && !table.spout && !table.bridge && !table.ride && !table.launcher && !table.ascent){
            table.v.y-=2.8f;table.v.x+=table.ball.x<120?1.4f:-1.4f;nudge=100-10*rank(4);
        }
        bool l=in.held(kLeft|kL|kB),r=in.held(kRight|kR|kA);
        table.tick(area,l,r);
        if(table.ride==1 || table.travel==1){
            save.logEvent(area,Routes);
            if(rank(3))gain(rank(3));
            write(c);
        }
        if(table.sound)c.audio().play(sfx::step());
        if(table.landed){mission();write(c);return;}
        if(table.bonus){
            if(!area)meter+=2;
            points=std::min(9999999,points+500);gain(2);c.audio().play(sfx::confirm());
            if(!table.hits)write(c);
        }
        if(table.loot){
            save.logEvent(area,Loot);
            points=std::min(9999999,points+5000);gain(10);write(c);
            c.audio().play(sfx::loadDone());
        }
        if(table.jackpot){
            save.logEvent(area,Jackpot);
            save.visit[area].lucky=true;
            table.treasure=1;
            points=std::min(9999999,points+3000);gain(8+2*rank(7));
            c.audio().play(sfx::loadDone());
        }
        if(table.hits){
            for(int i=0;i<7;i++)if(table.hits&(1<<i)){
                save.logEvent(area,Hits);
                if(i>=4)save.logEvent(area,Upper);
                if(combo)save.logEvent(area,Combo);
                chain=110+20*rank(6);combo=std::min(combo+1,8);
                score((100+25*std::max(0,rank(1)-1)+(i>=4?50*rank(9):0))*combo);gain(rank(1)?2:1);meter++;
            }
            c.audio().play(sfx::cursor());write(c);

        }
        if(meter>=goal()){
            meter=goal();
            if(!table.harbor){
                save.visit[area].seed+=unsigned(t)*2654435761u+c.frame()*1013904223u;
                if(!bossNext()){
                    revealed=nextFriend();
                    if(save.visit[area].recent[0]>=0 || save.local(area))save.visit[area].lucky=false;
                }
                write(c);
                if(revealed>=0 && rarity(revealed)==3 && !bossNext()){
                    static const Sfx shimmer={{0,{1,320,1820,.39f,.28f,Wave::Pulse12}},
                                              {8,{0,720,2520,.35f,.19f,Wave::Pulse25}}};
                    c.audio().play(shimmer);
                }else c.audio().play(sfx::confirm());
            }
            table.harbor=true;
        }
        if(table.ball.y>264){
            bool safe=guard || rescue;
            if(!guard && rescue)rescue=false;
            if(!safe)--balls;
            if(!balls){page=Over;write(c);c.audio().play(sfx::cancel());return;}
            ready(!safe);
            if(safe)say(guard?"セーブ！ もういちど":"とうだいが たすけた！");
            else say("のこり "+to_string(balls)+" きゅう");
        }
    }
    void draw(Console&,Screen&) override;
};
}
