#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "table.h"
#include "purse.h"
#include "balance.h"
#include "voyage.h"
#include "coach.h"

namespace uri::cards {
namespace {
constexpr auto title="うりぼうカジノ";
constexpr auto key="cards.record.v1";
constexpr auto walletKey="cards.purse.v1";
constexpr const char* rooms[]={"ビギナー","ミドル","ハイローラー","VIP ルーム","でんせつのディーラー"};
constexpr const char* items[]={"ほしぞらの カード","すみれの テーブル","シルクハット セット"};

enum Page { Lobby, Shop, Guide, Hit, Extra, Dealer, Swap, Bet, Call, Guess, Show, Result, Cover, Cinema, Archive, Draft, Duel, Credits, Restart };
const Sfx slide={{0,{2,2500,300,0.06f,0.25f,Wave::Noise}},{3,{1,220,100,0.04f,0.12f}}};

struct Club final:Scene {
    Coach coach;
    bool tieWon=false;
    Game duelGame() const {return voyage.stage==1?Black:voyage.stage==2?High:Poker;}
    string resultReason() const {
        if(usedGift==Shield) return "ながぐつで まけを ふせいだ";
        if(tieWon) return "おまもりで ひきわけが かちに";
        if(game==Black) {
            if(total(you,n)>21) return "21を こえたので まけ";
            if(total(cpu,m)>21) return "あいてが 21を こえた！";
            if(n==2 && total(you,n)==21 && win>0) return "さいしょの 21 で かち！";
            if(m==2 && total(cpu,m)==21 && win<0) return "あいてが さいしょから 21";
            if(!win) return "おなじ ごうけいで ひきわけ";
            return win>0?"きみの ほうが 21 に ちかい":"あいての ほうが 21 に ちかい";
        }
        if(fold) return win>0?"あいてが おりた":"じぶんが おりた";
        auto mine=score(you),theirs=score(cpu);
        if(mine==theirs) return "おなじ つよさで ひきわけ";
        if(mine[0]!=theirs[0]) return win>0?"きみの やくが つよい":"あいての やくが つよい";
        // Compare the decisive group first, then the remaining cards in rank order.
        constexpr const char* rankName[]={"","A","2","3","4","5","6","7","8","9","10","J","Q","K","A"};
        int k=1;
        while(mine[k]==theirs[k]) ++k;
        return string("おなじ やく  きみ ")+rankName[mine[k]]+"  あいて "+rankName[theirs[k]];
    }
    void openBook() {
        int start=0;
        string label;
        Hand hand=you;
        int size=n;
        if(game==Poker) {
            start=page==Call?2:page==Bet?1:page==Result?3:0;
            label=string("いまの やく  ")+roles[score(you)[0]];
        } else if(game==Black) {
            start=page==Extra?(chooseSplit?4:3):page==Result?2:0;
            label="いまの ごうけい  "+to_string(total(you,n));
        } else {
            if(page==Show || page==Result) hand[0]=cpu[0];
            label="2 3 4 5 6 7 8 9 10 J Q K A";
        }
        coach.book(game,hand,size,label,start);
    }
    Purse purse;
    Momentum form;
    SplitHands split;
    static constexpr auto formKey="cards.momentum.v1";
    int lastLosses=0,aggression=0,headStart=0;
    bool safety=false,savedHand=false,chooseSplit=false;
    int level() const {return story?(rivalIndex<2?0:rivalIndex):table;}
    int slot() const {return Momentum::slot(story,game,table,rivalIndex);}
    void beginMatch(Console& c) {
        headStart=rescue?0:form.lead(slot(),level());
        points=headStart+(story && voyage.has(Lead));
        rival=lastLosses=aggression=0;
        safety=!rescue && level()==0 && game!=High;
        begin(c);
    }
    void finishMatch(Console& c) {
        if(!rescue) {
            form.finish(slot(),win>0);
            c.saveData(formKey,form.save());
        }
    }
    bool canSplit() const {
        return n==2 && !split.phase && rank(you[0])==rank(you[1]);
    }
    void nextHand() {
        if(split.phase==1) {
            split.next(you,n);
            if(!split.aces && total(you,n)<21) {page=Hit;return;}
        }
        page=Dealer;
        delay=27;
    }
    int table=0,step=1,item=0,delta=0,oldLevel=0,streak=0;
    bool rescue=false,confirm=false;
    int wager() const { return minimum[table]*step; }
    void save(Console& c) { c.saveData(walletKey,purse.pack()); }
    Page page=Cover;
    Game game=Black;
    Deck deck;
    std::mt19937 rng;
    Hand you{},cpu{};
    int n=0,m=0,points=0,rival=0,stake=1,win=0,cursor=0,mask=0,changed=0;
    int record[3]{},clock=0,delay=0,deal=0;
    bool pause=false,fold=false;
    Voyage voyage;
    film::Movie movie;
    bool story=false,watchOnly=false,all=false,guard=false,bonus=false,redraw=false,peek=false;
    int menu=0,choice=0,usedGift=-1;
    void storeVoyage(Console& c) { c.saveData(voyageKey,voyage.pack()); }
    void home(Console& c) {
        story=pause=false;
        c.audio().stopAll();
        page=Cover;
    }
    void showFilm(Console& c,int chapter,bool replay=false,bool marathon=false) {
        if(replay && !voyage.canReplay(chapter,marathon)) {
            page=Archive;
            choice=0;
            return;
        }
        c.audio().stopAll();
        pause=false; watchOnly=replay; all=marathon;
        movie={chapter}; page=Cinema;
    }
    void prepare(Console& c) {
        choice=0;
        voyage.draft(rng);
        storeVoyage(c);
        page=voyage.offer?Draft:Duel;
    }
    void afterFilm(Console& c) {
        pause=false;
        c.audio().stopAll();
        if(watchOnly) {
            if(all && movie.chapter<5) showFilm(c,movie.chapter+1,true,true);
            else page=Archive;
            return;
        }
        voyage.seen=voyage.stage+1;
        if(voyage.stage==5) {
            voyage.clears=std::min(9999,voyage.clears+1);
            storeVoyage(c);
            page=Credits;
        } else prepare(c);
    }
    bool rivalBell=false;
    void challenge(Console& c) {
        story=true; rivalIndex=voyage.stage;
        rivalBell=rivalIndex>=3;
        rescue=false;
        game=duelGame();
        table=0;
        guard=voyage.has(Shield); bonus=voyage.has(Bonus);
        redraw=voyage.has(Replace); peek=voyage.has(Look);
        streak=0;
        beginMatch(c);
    }
    void navigate(Console& c,int dir,bool a,bool b) {
        auto& in=c.input();
        if(page==Cover) {
            if(dir) {menu=(menu+dir+4)%4; c.audio().play(sfx::cursor());}
            if(b) c.goToMenu();
            else if(a) {
                if(menu==1) {page=Lobby;table=0;game=Black;}
                else if(menu==2) {coach.mode=Coach::School;coach.game=High;}
                else if(menu==3) {page=Archive;choice=0;}
                else if(voyage.seen==6) page=Restart;
                else if(voyage.seen<=voyage.stage) showFilm(c,voyage.stage);
                else prepare(c);
            }
        } else if(page==Cinema) {
            if(in.pressed(kStart)) {
                pause=!pause;
                if(pause) c.audio().stopAll();
                else c.audio().playMusic(film::music(movie.chapter,movie.beat()));
            } else if(pause) {
                if(b) home(c);
                else if(a) afterFilm(c);
            } else {
                if(in.pressed(kLeft)) {
                    c.audio().stopAll();
                    movie.previous();
                }
                film::sound(c.audio(),movie.chapter,movie.beat(),movie.tick);
                if(movie.advance()) afterFilm(c);
            }
        } else if(page==Archive) {
            int n=voyage.archiveRows();
            if(b) home(c);
            else if(n>0) {
                choice=(choice+n+dir)%n;
                bool marathon=voyage.clears && choice==0;
                int chapter=marathon?0:choice-(voyage.clears>0);
                if(a) showFilm(c,chapter,true,marathon);
            }
        } else if(page==Restart) {
            if(b) home(c);
            else if(a) {
                voyage={0,0,0,0,voyage.clears};
                storeVoyage(c);
                showFilm(c,0);
            }
        } else if(page==Draft) {
            choice=(choice+dir+3)%3;
            if(b) home(c);
            else if(a) {
                voyage.bag|=1<<voyage.option(choice);
                voyage.offer=0;
                storeVoyage(c);
                page=Duel;
                c.audio().play(sfx::confirm());
            }
        } else if(page==Duel) {
            if(b) home(c);
            else if(in.pressed(kSelect) || (a && coach.fresh(duelGame()))) coach.invite(duelGame());
            else if(a) challenge(c);
        } else if(page==Credits && (a||b)) home(c);
    }
    void storyDraw(Screen& s) {
        using namespace film;
        if(page==Cover) return cover(s,clock,menu,voyage);
        if(page==Cinema) {
            movie.draw(s);
            if(pause) {
                s.roundRect(14,91,212,90,ink,gold);
                center(s,105,"PAUSE",gold,2);
                center(s,137,"START つづける");
                center(s,157,"A スキップ    B タイトル",mint);
            }
            return;
        }
        felt(s,2);
        if(page==Archive) {
            center(s,25,"THEATER",gold,2);
            if(!voyage.archiveRows()) {
                center(s,117,"まだ えいぞうが ありません");
                center(s,141,"ものがたりを すすめよう",mint);
                center(s,256,"B もどる",mint);
            } else {
                int offset=voyage.clears>0;
                if(offset) panel(s,56,"ぜんぺん  10:20",choice==0);
                for(int i=0;i<voyage.unlocked();i++)
                    panel(s,56+(i+offset)*27,acts[i],choice==i+offset);
                if(!offset) center(s,226,"クリアで ぜんぺん かいほう",gold);
                center(s,256,"A さいせい    B もどる",mint);
            }
        } else if(page==Restart || page==Credits) {
            center(s,32,page==Credits?"FIN":"NEW VOYAGE",gold,2);
            actor(s,Mio,120,182,3,1,clock);
            center(s,201,page==Credits?"さいごの たびを おえました":"おまもりを リセットしますか？");
            center(s,222,"シアターの きろくは のこります",mint);
            center(s,253,page==Credits?"A タイトルへ":"A あらたなたび    B もどる");
        } else if(page==Draft) {
            center(s,24,"CHOOSE ONE",gold,2);
            center(s,56,"たびの おまもりを ひとつ",mint);
            for(int i=0;i<3;i++) {
                panel(s,83+48*i,gifts[voyage.option(i)],i==choice);
                center(s,111+48*i,effects[voyage.option(i)]);
            }
            center(s,249,"↑↓ えらぶ   A きめる   B もどる",gold);
        } else {
            int k=voyage.stage;
            constexpr const char* thought[]={
                "4にんに かてば ねえちゃんに あえる",
                "リンにも きちんと あやまりたい",
                "あのひの きろくを みせてもらおう",
                "あと ひとり。ねえちゃんに あいたい",
                "もう うそは つかない。ほんきで いくよ"
            };
            center(s,18,"0"+to_string(k+1)+"   "+acts[k],gold);
            center(s,31,thought[k],paper);
            actor(s,rivals[k],120,129,2,-1,clock,true);
            center(s,135,string("VS  ")+who[rivals[k]],paper,2);
            center(s,161,tells[k],gold);
            center(s,180,k==2?"ハイ&ロー":k==1?"ブラックジャック  5てん せんしゅ":"ポーカー  5てん せんしゅ",mint);
            center(s,198,k==2?"A たかい   B ひくい":k==1?"A ひく   B とめる":"←→ A ふだを えらぶ   B こうかん");
            int extra=form.lead(Momentum::slot(true,0,0,k),k<2?0:k);
            if(extra) center(s,218,"れんぱい おうえん +"+to_string(extra)+" PT",gold);
            else center(s,218,"START で おまもりを かくにん");
            if(k>=3) center(s,232,"あいても ベル：しょかいの かち +1",pink);
            center(s,252,coach.fresh(duelGame())?"A あそびかた   B タイトル":"A しょうぶ  SELECT れんしゅう",gold);
        }
    }
    int rivalIndex=0;
    bool looking=false;
    void enter(Console& c) override {
        coach.load(c);
        voyage.load(c.loadData(voyageKey));
        std::istringstream data(c.loadData(key));
        for(auto& v:record) if(!(data>>v) || v<0 || v>999999) v=0;
        purse.load(c.loadData(walletKey));
        form.load(c.loadData(formKey));
        rng.seed(c.frame()+731);
    }
    void start(Console& c) {
        rescue=purse.coins<minimum[0];
        if(rescue) { game=High; table=0; step=1; }
        else if(!purse.reserve(table,step)) { c.audio().play(sfx::buzz()); return; }
        save(c);
        points=rival=delta=0;
        oldLevel=purse.level();
        beginMatch(c);
    }
    void begin(Console& c) {
        rng.discard(c.frame()%101);
        deck.shuffle(rng);
        split={}; savedHand=false;
        looking=false; usedGift=-1;
        n=m=game==Poker?5:game==Black?2:1;
        for(int i=0;i<n;i++) { you[i]=deck.draw(); cpu[i]=deck.draw(); }
        stake=1; cursor=mask=changed=0; fold=false;
        deal=4*n+6;
        page=game==Poker?Swap:game==Black?Hit:Guess;
        if(game==Black && (total(you,n)==21 || total(cpu,m)==21)) {
            page=Dealer; delay=24;
        }
    }
    bool over() const { return game==High ? win<0 || points>=(rescue?1:goal[table]) : std::max(points,rival)>=5; }
    void settle(Console& c,int result) {
        win=result;
        page=Result;
        // Ignore ties. Once per beginner match the third straight loss costs no points.
        if(win<0 && safety && lastLosses>=2 && !(story && guard)) {
            win=0; safety=false; savedHand=true; lastLosses=0;
        }
        tieWon=story && !win && !savedHand && voyage.has(Draw);
        if(tieWon) {win=1; usedGift=Draw;}
        else if(story && win<0 && guard) {guard=false;win=0;usedGift=Shield;}
        if(win>0) lastLosses=0;
        if(win<0) ++lastLosses;
        if(story) {
            if(win>0) {
                if(bonus) {bonus=false; ++stake;usedGift=Bonus;}
                if(points<rival && voyage.has(Chase)) {++stake;usedGift=Chase;}
                points+=stake;
            } else if(win<0) {
                if(rivalBell) {++stake; rivalBell=false; usedGift=Bonus;}
                rival+=stake;
            }
            if(over()) finishMatch(c);
            if(over() && win>0) {
                ++voyage.stage;
                storeVoyage(c);
            }
            c.audio().play(win>0?sfx::loadDone():win<0?sfx::buzz():sfx::cancel());
            return;
        }
        if(win>0) points+=stake;
        if(win<0) rival+=stake;
        int old=record[game];
        if(game==High) {
            if(win>0) streak=std::min(streak+1,999999);
            if(win<0) streak=0;
            record[game]=std::max(old,streak);
        }
        else if(points>=5 && old<999999) ++record[game];
        if(over()) {
            finishMatch(c);
            delta=purse.finish(win>0,rescue);
            save(c);
        }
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
        if(coach.mode!=Coach::Off) return coach.update(c);
        if(page>=Cover) return navigate(c,dir,a,b);
        if(page==Lobby) {
            if(dir && purse.coins>=100) {game=Game((game+3+dir)%3); c.audio().play(sfx::cursor());}
            if(in.pressed(kStart)) { page=Shop; confirm=false; }
            else if(a) {
                if(purse.coins<100) {game=High;table=0;}
                while(table && (table>purse.level() || minimum[table]>purse.coins)) --table;
                step=1; streak=0;
                page=Guide; c.audio().play(sfx::confirm());
            } else if(b) home(c);
            return;
        }
        if(page==Shop) {
            if(b) {if(confirm) confirm=false; else page=Lobby;}
            else if(dir && !confirm) {item=(item+3+dir)%3; c.audio().play(sfx::cursor());}
            else if(a) {
                if(!(purse.owned&(1<<item)) && !confirm && purse.coins>=prices[item]) confirm=true;
                else {
                    bool ok=purse.equip(item);
                    if(ok) save(c);
                    c.audio().play(ok?sfx::confirm():sfx::buzz());
                    confirm=false;
                }
            }
            return;
        }
        if(page==Guide) {
            if(purse.coins>=100) {
                if(in.pressed(kUp|kDown)) {table=(table+dir+5)%5; step=1;}
                else if(dir) step=(step-1+dir+5)%5+1;
                if(dir) c.audio().play(sfx::cursor());
            }
            if(b) page=Lobby;
            else if(in.pressed(kSelect) || (a && coach.fresh(game) &&
                    (purse.coins<100 || (table<=purse.level() && wager()<=purse.coins)))) coach.invite(game);
            else if(a) start(c);
            return;
        }
        if(in.pressed(kSelect)) {openBook(); return;}
        if(in.pressed(kStart)) {pause=!pause;return;}
        if(pause) {
            if(b) {
                if(story) home(c);
                else {pause=false; purse.finish(false); page=Lobby;}
            }
            else if(a) pause=false;
            return;
        }
        if(deal) {
            if(deal%4==2) c.audio().play(slide);
            --deal; return;
        }
        if(story && (page==Swap || page==Hit || page==Guess)) {
            if(redraw && !split.phase && in.pressed(kL)) {redraw=false;begin(c);return;}
            if(peek && in.pressed(kR)) {peek=false;looking=true;c.audio().play(sfx::confirm());return;}
        }
        switch(page) {
        case Result:
            if(story && over()) {
                if(b) home(c);
                else if(a) {
                    story=false;
                    if(win>0) showFilm(c,voyage.stage);
                    else page=Duel;
                }
                break;
            }
            if(over()) {
                if(b) page=Lobby;
                else if(a) {
                    if(rescue || purse.coins<wager()) { table=0; step=1; }
                    if(purse.coins<100) { game=High; streak=0; }
                    page=Guide;
                }
            } else if(a) {
                if(game==High) {
                    looking=false; usedGift=-1; stake=1; you[0]=cpu[0]; cpu[0]=deck.draw(); page=Guess; deal=10;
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
            if(n==2 && !split.phase && (in.pressed(kUp) || (canSplit() && in.pressed(kDown)))) {
                chooseSplit=in.pressed(kDown);
                page=Extra;
            } else if(a) {
                you[n++]=deck.draw(); c.audio().play(slide);
                if(total(you,n)>=21) nextHand();
            } else if(b) nextHand();
            break;
        case Extra:
            if(b) page=Hit;
            else if(a) {
                c.audio().play(slide);
                if(chooseSplit) {
                    split.start(you,deck);
                    page=Hit;
                    if(split.aces || total(you,n)>=21) nextHand();
                } else {
                    stake=2;
                    you[n++]=deck.draw();
                    nextHand();
                }
            }
            break;
        case Dealer:
            if(--delay==0) {
                bool live=total(you,n)<=21 || (split.phase && total(split.other,split.size)<=21);
                bool natural=!split.phase && n==2 && total(you,n)==21;
                if(live && !natural && total(cpu,m)<17) {
                    cpu[m++]=deck.draw(); delay=27; c.audio().play(slide);
                } else if(split.phase) {
                    int net=split.result(you,n,total(cpu,m));
                    stake=std::abs(net);
                    settle(c,(net>0)-(net<0));
                } else {
                    if(natural) stake=2;
                    settle(c,blackjack(you,n,cpu,m));
                }
            }
            break;
        case Swap:
            if(in.pressed(kUp)) {mask=exchangeMask(you);c.audio().play(sfx::cursor());}
            else if(dir) { cursor=(cursor+dir+5)%5; c.audio().play(sfx::cursor()); }
            if(a) {mask^=1<<cursor; c.audio().play(sfx::confirm());}
            else if(b) {
                for(int i=0;i<5;i++) if(mask&(1<<i)) you[i]=deck.draw();
                changed=cpuDraw(cpu,deck);
                page=Bet; deal=12;
            }
            break;
        case Bet:
            if(a||b) {
                // Use only the CPU's hand and public information, including prior bets.
                auto hand=score(cpu);
                int discarded=0;
                for(int i=0;i<5;i++) discarded+=(mask>>i)&1;
                int strength=pokerChance(hand,discarded,level(),a,aggression);
                if(story && rivalIndex==0 && !hand[0] && !a) strength=65;
                if(story && rivalIndex==3 && !hand[0]) strength=a?12+aggression*25:3;
                aggression=a?std::min(3,aggression+1):std::max(0,aggression-1);
                int roll=int(rng()%100);
                if(a) {
                    if(roll<strength) showdown(c,2);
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
        center(s,17,"URIBOU CASINO",gold,2);
        for(int i=0;i<5;i++) {
            int d=std::abs(i-2);
            card(s,25+38*i,40+d*4-(i==2 && clock%70<35?2:0),i==2?-1:8+i+13*(i%4),false,purse.worn);
        }
        center(s,111,to_string(purse.coins)+" C",gold,2);
        int level=purse.level();
        center(s,133,level==4?"★ LEGEND ★":"NEXT  "+to_string(gates[level+1])+" C",mint);
        if(purse.coins<100) {
            panel(s,169,"きゅうさい チャレンジ",true);
            center(s,204,"1かい あてて 500 C ゲット！");
        } else {
            for(int i=0;i<3;i++) panel(s,148+i*25,names[i],game==i);
            center(s,227,(game==High?"れんぞく せいかい  ":"つうさん しょうり  ")+to_string(record[game]),gold);
        }
        center(s,244,"START ショップ",mint);
        center(s,261,"↑↓ えらぶ   A あそぶ   B ホーム");
    }
    void shop(Screen& s,int preview) {
        center(s,20,"BOUTIQUE",gold,2);
        center(s,44,to_string(purse.coins)+" C",mint);
        card(s,48,61,-1,false,preview);
        mascot(s,126,76,clock/20%2,preview,3);
        for(int i=0;i<3;i++) {
            int bit=1<<i;
            string tag=(purse.worn&bit)?"ON":(purse.owned&bit)?"OFF":to_string(prices[i])+"C";
            panel(s,134+26*i,string(items[i])+"  "+tag,i==item);
        }
        bool own=purse.owned&(1<<item);
        center(s,222,confirm?"こうにゅう しますか？":own?"もっている":purse.coins<prices[item]?"コインが たりない":"おためし ちゅう",gold);
        center(s,250,confirm?"A かう   B やめる":own?"A きりかえ   B ロビー":"A こうにゅう   B ロビー");
    }
    void guide(Screen& s) {
        bool free=purse.coins<100;
        center(s,18,names[game],gold,2);
        center(s,42,"もちコイン  "+to_string(purse.coins),mint);
        center(s,61,free?"きゅうさい チャレンジ":string("↑ ")+rooms[table]+" ↓",gold);
        bool locked=table>purse.level();
        string cost=locked?"LOCK "+to_string(gates[table]):free?"FREE":"← "+to_string(wager())+" C →";
        center(s,79,cost,locked?pink:paper,2);
        center(s,103,free?"1かい あてれば +500 C":locked?"さいこう しょじきんで かいほう":wager()>purse.coins?"コインが たりない":"WIN +"+to_string(std::min(wager(),Purse::cap-purse.coins))+"   LOSE -"+to_string(wager()),gold);
        const char* tips[][6]={
            {"21 に ちかいほうが かち","さいしょの 21 で かつと 2てん","↑ ダブル  1まいだけ ひき 2てん","↓ おなじ すうじは 2つに わける","ディーラーは 17 で とまる","A ひく    B とめる"},
            {"5まいで つよい やくを つくろう","←→ と A で かえるふだを えらぶ","B で こうかん  0まい でも OK","ベットに のれば 2てんしょうぶ","おりたら 1てん まけ","↑ おすすめの ふだに マーク"},
            {"つぎの カードを よそうしよう","2 が さいじゃく  A が さいきょう","おなじ すうじは ひきわけ","はずしたら しゅうりょう","のこりの まいすうが ヒント","A たかい    B ひくい"}};
        center(s,122,game==High?to_string(free?1:goal[table])+"かい あてよう":"さきに 5てん とれば かち",mint);
        for(int i=0;i<6;i++) center(s,140+14*i,tips[game][i],i==5?gold:paper);
        int extra=form.lead(Momentum::slot(false,game,table,0),table);
        if(!free && extra) center(s,232,"れんぱい おうえん  +"+to_string(extra)+" PT",gold);
        else if(!free && !table && game!=High) center(s,232,"3れんぞく しってんを 1かい ガード",mint);
        else center(s,232,free?"むりょうで なんどでも OK":"とちゅうで やめると まけ",mint);
        if(!free && !locked) center(s,244,"さんかひは 1しあいぶん。PT は てんすう",paper);
        center(s,257,!free && (locked || wager()>purse.coins)?"↑↓ テーブル    B もどる":
            coach.fresh(game)?"A あそびかた   B もどる":"A はじめる  SELECT れんしゅう",gold);
    }
    void row(Screen& s,const Hand& hand,int count,int y,bool top) {
        int step=std::min(43,174/std::max(1,count-1));
        for(int i=0;i<count;i++) {
            bool marked=page==Swap && !top && (mask&(1<<i));
            bool hide=!(story && looking) && top && (((page==Hit || page==Extra || (game==Black && deal)) && i>0)||page==Swap||page==Bet||page==Call);
            int x=101+(2*i-count+1)*step/2;
            int lift=std::max(0,deal-4*(count-i-1)-2)*3;
            card(s,x,y-(marked?8:0)-lift,hide?-1:hand[i],marked,purse.worn);
            if(!top && page==Swap && cursor==i) art::drawArrow(s,x+16,y+61,2,gold);
        }
    }
    void draw(Console&,Screen& s) override {
        if(coach.mode!=Coach::Off) return coach.draw(s);
        if(page>=Cover) return storyDraw(s);
        int preview=page==Shop?purse.worn|(1<<item):purse.worn;
        felt(s,preview);
        if(page==Shop) return shop(s,preview);
        if(page==Lobby) return lobby(s);
        if(page==Guide) return guide(s);
        bool open=page==Show || page==Result;
        if(story) {
            string help=usedGift==Bonus && win<0?"ベル +1 PT":usedGift>=0?gifts[usedGift]:string(redraw && !split.phase?" L リセット":"")+(peek?" R みる":"");
            center(s,15,string(film::who[rivals[rivalIndex]])+"  "+help,gold);
        } else if(page==Result && over()) center(s,15,"COIN  "+to_string(purse.coins),gold);
        else center(s,15,string(rooms[table])+" "+to_string(purse.held)+"C  SELECT ?",gold);
        if(game==High) {
            if(headStart) center(s,66,"おうえん +"+to_string(headStart)+" PT",gold);
            center(s,40,to_string(points)+" / "+to_string(rescue?1:goal[table]),paper,2);
            card(s,42,86,you[0]);
            card(s,159,86-deal*2,open || (story && looking)?cpu[0]:-1,false,purse.worn);
            center(s,104,open?(win>0?"OK":win<0?"NO":"="):"?",gold,2);
            center(s,157,"NOW",mint,1,61); center(s,157,"NEXT",mint,1,178);
            int hi=0,lo=0;
            for(int i=deck.next-1;i<52;i++) {
                hi+=rank(deck.cards[i])>rank(you[0]);
                lo+=rank(deck.cards[i])<rank(you[0]);
            }
            if(!open) center(s,181,"HIGH "+to_string(hi)+"    LOW "+to_string(lo),gold);
            if(!story) center(s,198,"STREAK "+to_string(streak)+"   BEST "+to_string(record[2]),mint);
        } else {
            string cpuInfo=game==Poker?(open?roles[score(cpu)[0]]:page==Swap?"???":to_string(changed)+"まい こうかん"):
                (page==Hit || page==Extra || deal)?"?":to_string(total(cpu,m));
            string yours=game==Poker?roles[score(you)[0]]:to_string(total(you,n));
            center(s,31,"CPU  "+cpuInfo,mint);
            row(s,cpu,m,43,true);
            center(s,111,"CPU "+to_string(rival)+"    / 5 /    YOU "+to_string(points),gold);
            row(s,you,n,136,false);
            if(split.phase) {
                string last=to_string(total(split.other,split.size));
                center(s,206,split.phase==1?"1: "+yours+" ←    2: "+last:
                    "1: "+last+"    2: "+yours+(page==Hit?" ←":""),mint);
            } else center(s,206,"YOU  "+yours);
            if(savedHand) center(s,122,"3れんぱい ガード！",mint);
            else if(page==Result && !split.phase) center(s,122,resultReason(),mint);
            else if(safety && lastLosses>=2 && !over()) center(s,122,"ガード ON",mint);
            else if(split.phase && page==Result) {
                int dealer=total(cpu,m);
                auto verdict=[dealer](int v) {return v>21?"LOSE":dealer>21 || v>dealer?"WIN":v==dealer?"DRAW":"LOSE";};
                center(s,122,string("1 ")+verdict(total(split.other,split.size))+"   2 "+verdict(total(you,n)),mint);
            }
            else if(headStart && !over()) center(s,122,"おうえん +"+to_string(headStart)+" PT",mint);

        }
        if(!pause) s.roundRect(12,221,216,53,ink,jade);
        if(!pause) switch(page) {
        case Hit:
            center(s,231,split.phase?(split.phase==1?"1つめの て":"2つめの て"):
                n>2?"21 に ちかづけよう":canSplit()?"↑ ダブル    ↓ スプリット":"↑ ダブル",mint);
            center(s,252,"A ひく      B とめる"); break;
        case Extra:
            center(s,231,chooseSplit?"2つの てで 1てんずつ しょうぶ":"1まい ひいて 2てんしょうぶ",gold);
            center(s,252,"A けってい    B やめる"); break;
        case Dealer: center(s,242,"DEALER",gold); break;
        case Swap: center(s,231,"←→ A マーク   ↑ おすすめ",mint);
            center(s,252,mask?"B マークしたふだを こうかん":"B そのまま しょうぶ"); break;
        case Bet: center(s,231,"ベットで 2てんしょうぶ？",gold); center(s,252,"A 2てんに さそう  B みおくる"); break;
        case Call: center(s,231,"あいてが 2てんを ていあん！",pink); center(s,252,"A 2てんしょうぶ   B おりる"); break;
        case Guess: center(s,231,"2 3 4 5 6 7 8 9 10 J Q K A",mint); center(s,252,"A たかい HIGH   B ひくい LOW"); break;
        case Show: center(s,241,fold?(win>0?"CPU FOLD":"YOU FOLD"):"OPEN !",gold); break;
        case Result: {
            string label=win==0?"DRAW":win>0?"WIN":"LOSE";
            if(story && over()) {
                center(s,226,win>0?"VICTORY":"RETRY",win>0?gold:pink,2);
                center(s,254,win>0?"A つづきへ   B タイトル":"A さいちょうせん   B タイトル");
            } else if(over()) {
                center(s,226,label+" "+(delta>0?"+":"")+to_string(delta)+" C",win<0?pink:gold,2);
                if(oldLevel<purse.level()) center(s,245,string("NEW  ")+rooms[purse.level()],mint);
                center(s,259,"A つぎの BET    B ロビー");
            } else {
                if(savedHand) label="GUARD";
                else if(fold && win) label=string(win>0?"CPU FOLD +":"YOU FOLD -")+to_string(stake);
                else if(game!=High && win) label+=string(win>0?" +":" -")+to_string(stake)+" PT";
                center(s,227,label,win<0?pink:gold,2);
                center(s,254,"A つぎへ   SELECT ルール");
            }
            break;
        }
        default: break;
        }
        if(pause) {
            s.blendRect(0,0,240,288,ink,10);
            if(story) {
                s.roundRect(6,50,228,204,ink,gold);
                center(s,62,"PAUSE",gold,2);
                int y=93;
                for(int g=0;g<Count;g++) if(voyage.bag&(1<<g)) {
                    bool off=(g==Replace && !redraw)||(g==Look && !peek)||(g==Shield && !guard)||(g==Bonus && !bonus);
                    center(s,y,effects[g],off?film::sea:paper);y+=20;
                }
                if(rivalBell) center(s,188,"あいて：おうごんの ベル",pink);
                center(s,209,"A つづける   B タイトル",mint);
                center(s,230,"SELECT  ルールを みる",gold);
                return;
            }
            s.roundRect(10,73,220,145,ink,gold);
            if(safety) center(s,84,"3れんぞく しってんを 1かい ガード",mint);
            if(headStart) center(s,193,"れんぱい おうえん +"+to_string(headStart)+" PT",mint);
            center(s,105,"PAUSE",gold,2);
            if(purse.held) center(s,131,"やめると -"+to_string(purse.held)+" C",pink);
            center(s,151,"A つづける   B ロビー");
            center(s,169,"SELECT  ルールを みる",gold);
        }
    }
};
struct Cart final:Cartridge {
    std::string_view title() const override { return cards::title; }
    std::string_view description() const override { return "6ばん さんばし\nA:きどう"; }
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
