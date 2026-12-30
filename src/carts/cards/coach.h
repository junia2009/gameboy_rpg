#pragma once
#include "table.h"
#include "../../core/console.h"

namespace uri::cards {
enum Game { Black, Poker, High };
inline constexpr const char* names[]={"ブラックジャック","ドローポーカー","ハイ&ロー"};
inline constexpr const char* roles[]={"ハイカード","ワンペア","ツーペア","スリーカード","ストレート",
    "フラッシュ","フルハウス","フォーカード","ストレートフラッシュ"};
inline constexpr auto coachKey="cards.lesson.v1";

struct Note {
    const char* title;
    const char* first;
    const char* second;
    const char* tip;
};
inline constexpr Note blackNotes[]={
    {"21に ちかづけよう","A で 1まい ひく。B で とめる。","22いじょうに なると すぐ まけ。","あいては 17いじょうで とまるよ"},
    {"すうじの よみかた","2から10は そのまま たすよ。","J Q K は 10。A は 1か 11。","A は 21を こえないように かわる"},
    {"どうやって かつの？","21いかで あいてより おおきければ 1てん","さいしょの 2まいで 21なら かつと 2てん","5てん とれば しあいに かち！"},
    {"ダブル","さいしょに ↑ で えらび A で けってい","1まいだけ ひいて じどうで とまるよ","かっても まけても 2てん うごく"},
    {"スプリット","おなじ すうじが 2まいなら ↓ と A","2つに わけて 1てんずつ しょうぶ","A を わけたら 1まいずつ ひいて おわり"}
};
inline constexpr Note pokerNotes[]={
    {"ふだを かえる","5まいの くみあわせを やくと よぶよ。","←→で うごかし A で かえるふだを えらぶ","↑で おすすめ。Bで 1かいだけ こうかん"},
    {"ベットと チェック","ベットは 2てんで しょうぶの おさそい。","チェックは さそうのを みおくること。","ふたりとも チェックなら 1てんしょうぶ"},
    {"のる？ おりる？","あいての ベットに のると 2てんしょうぶ","おりると 1てんだけ うしなうよ。","じぶんが さそって あいてが おりたら +1"},
    {"おなじ やくの とき","やくを つくる すうじが おおきいほうが かち","それも おなじなら のこりの ふだで くらべる","マークの つよさは おなじ。5てん せんしゅ"}
};
inline constexpr Note highNotes[]={
    {"つぎの ふだを あてよう","いまの ふだより おおきいなら A","ちいさいなら B。マークは みなくて OK","おなじ すうじなら ひきわけ"},
    {"すうじの じゅんばん","2 3 4 5 6 7 8 9 10 J Q K A","2 が いちばん ひくく、A が いちばん たかい","K より たかいのは A だけ！"},
    {"のこりの まいすう","HIGH は いまより おおきい ふだの かず","LOW は ちいさい ふだの かず","おおいほうが あたりやすい。はずすと おわり"}
};
struct Example { Hand cards; const char* hint; };
inline constexpr Example examples[]={
    {{12,22,31,42,0},"そろっていない。いちばん たかい ふだで しょうぶ"},
    {{5,18,9,29,40},"おなじ すうじが 2まい"},
    {{5,18,2,28,39},"2まいずつの くみが ふたつ"},
    {{5,18,31,2,39},"おなじ すうじが 3まい"},
    {{2,16,30,44,6},"すうじが 5つ つづく。A2345 も OK"},
    {{0,2,5,7,10},"5まい ぜんぶ おなじ マーク"},
    {{5,18,31,2,28},"3まいの くみと 2まいの くみ"},
    {{5,18,31,44,2},"おなじ すうじが 4まい"},
    {{8,9,10,11,12},"おなじ マークで すうじが 5つ つづく"}
};
inline void fan(Screen& s,const Hand& h,int n,int y,int raised=-1) {
    for(int i=0;i<n;i++) card(s,101+(2*i-n+1)*21,y-(i==raised?8:0),h[i],i==raised);
}

// An overlay owns every practice card. It never advances the match or its RNG.
struct Coach {
    enum Mode { Off, School, Invite, Play, Finish, Book };
    Mode mode=Off,back=Off;
    int known=0,step=0,cursor=0,index=0;
    Game game=Black;
    bool marked=false,wrong=false,bet=false;
    Hand live{};
    int liveCount=0;
    string context;
    void load(Console& c) {
        auto data=c.loadData(coachKey);
        if(data.size()==1 && data[0]>='0' && data[0]<='7') known=data[0]-'0';
    }
    bool fresh(Game g) const {return !(known&(1<<g));}
    void remember(Console& c) {
        known|=1<<game;
        c.saveData(coachKey,to_string(known));
    }
    void invite(Game g) {game=g; mode=Invite;back=Off;}
    void practice() {
        step=cursor=0; marked=wrong=bet=false; mode=Play;
    }
    int pages() const {
        if(game==Poker) return std::size(pokerNotes)+std::size(examples);
        return game==Black?std::size(blackNotes):std::size(highNotes);
    }
    void book(Game g,const Hand& cards,int count,string info,int start) {
        game=g;live=cards;liveCount=count;context=info;index=start;back=Off;mode=Book;
    }
    int rolePage() const {
        return int(std::size(pokerNotes))+(liveCount==5?score(live)[0]:0);
    }
    void update(Console& c) {
        auto& in=c.input();
        bool a=in.pressed(kA),b=in.pressed(kB);
        int dir=int(in.pressed(kRight|kDown))-int(in.pressed(kLeft|kUp));
        if(mode==Book) {
            if(in.pressed(kSelect|kB|kStart)) mode=back;
            else if(game==Poker && in.pressed(kUp)) index=rolePage();
            else if(a || dir) index=(index+pages()+(dir?dir:1))%pages();
            return;
        }
        if(mode==School) {
            if(dir) game=Game((game+3+dir)%3);
            if(b) mode=Off;
            else if(a) {back=School; practice();}
            else if(in.pressed(kSelect)) {
                book(game,{},0,"",0); back=School;
            }
            return;
        }
        if(mode==Invite) {
            if(b) mode=Off;
            else if(in.pressed(kStart)) {remember(c);mode=Off;}
            else if(a) practice();
            return;
        }
        if(mode==Finish) {
            if(a || b) mode=back;
            else if(in.pressed(kStart)) practice();
            return;
        }
        if(in.pressed(kStart)) {mode=back;return;}
        int before=step;
        if(game==Poker && step==0 && dir) {
            cursor=in.pressed(kUp)?4:(cursor+5+dir)%5;
            if(in.pressed(kUp)) marked=true;
            wrong=false;
            c.audio().play(sfx::cursor());
            return;
        }
        if(!a && !b) return;
        wrong=false;
        if(game==Black) {
            if(step==0 && a) ++step;
            else if(step==1 && b) ++step;
            else if(step==2 && a) mode=Finish;
            else wrong=true;
        } else if(game==Poker) {
            if(step==0 && a && cursor==4) marked=!marked;
            else if(step==0 && b && marked) ++step;
            else if(step==1) {bet=a;step=a?3:2;}
            else if(step==2 && a) ++step;
            else if(step==3 && a) mode=Finish;
            else wrong=true;
        } else {
            if(step==0 && a) ++step;
            else if(step==1 && b) ++step;
            else if(step==2 && a) mode=Finish;
            else wrong=true;
        }
        if(mode==Finish) {remember(c);c.audio().play(sfx::loadDone());}
        else if(wrong) c.audio().play(sfx::cancel());
        else c.audio().play(before==step?sfx::cursor():sfx::confirm());
    }
    void drawBook(Screen& s) const {
        int role=index-int(std::size(pokerNotes));
        bool example=game==Poker && role>=0;
        center(s,20,string(names[game])+"   "+to_string(index+1)+"/"+to_string(pages()),gold);
        if(example) {
            center(s,46,"やくの つよさ  "+to_string(role+1)+" / 9",mint);
            bool current=liveCount==5 && index==rolePage();
            fan(s,current?live:examples[role].cards,5,72);
            center(s,147,roles[role],gold,2);
            center(s,181,examples[role].hint);
            center(s,207,current?"きみの てふだ":"みほん   1 が よわい   9 が つよい",mint);
        } else {
            const Note& p=game==Black?blackNotes[index]:game==High?highNotes[index]:pokerNotes[index];
            center(s,46,p.title,mint);
            if(liveCount) {
                if(liveCount<=5) fan(s,live,liveCount,70);
                else for(int i=0;i<liveCount;i++) card(s,14+i*172/(liveCount-1),70,live[i]);
                center(s,138,context,gold);
            } else mascot(s,90,81,0,4,3);
            center(s,161,p.first);center(s,181,p.second);center(s,204,p.tip,gold);
        }
        center(s,236,game==Poker && liveCount==5 && index==rolePage()?"←→ ほかの やくの みほん":game==Poker?(liveCount?"↑ きみの てふだへ":"↑ やくの みほんへ"):"A つぎへ",mint);
        center(s,258,"←→ ページ    B もどる");
    }
    void draw(Screen& s) const {
        felt(s,0);
        if(mode==Book) return drawBook(s);
        center(s,19,mode==School?"カードきょうしつ":names[game],gold,2);
        if(mode==School || mode==Invite || mode==Finish) {
            mascot(s,89,65,0,4,3);
            if(mode==School) {
                center(s,110,"コインを つかわず やってみよう",mint);
                center(s,124,"はじめてなら ハイ&ロー から！",gold);
                for(int i=0;i<3;i++) panel(s,139+i*27,string(names[i])+(fresh(Game(i))?"":"  ★"),i==game);
                center(s,233,"SELECT ルールと みほん",mint);
                center(s,257,"↑↓ えらぶ  A れんしゅう  B もどる");
            } else if(mode==Invite) {
                center(s,108,game==Black?"21を こえずに 21に ちかづこう":
                    game==Poker?"5まいの くみあわせで しょうぶ":"つぎの ふだの だいしょうを あてよう",gold);
                center(s,128,"まずは いっしょに やってみる？");
                center(s,146,"れんしゅうは コイン 0 で OK",mint);
                panel(s,169,"A  れんしゅうする",true);
                center(s,213,"START れんしゅうを とばす");
                center(s,255,"B もどる",gold);
            } else {
                center(s,119,"★ できた！ ★",gold,2);
                center(s,156,game==High?"あてつづけて ゴールを めざそう":"ほんばんは さきに 5てんで かち！");
                center(s,178,"こまったら SELECT で ルール",mint);
                panel(s,201,"A  もどる",true);
                center(s,251,"START もういちど");
            }
            return;
        }
        center(s,44,"れんしゅう    START で おわる",mint);
        const char *one="",*two="",*action="";
        if(game==Black) {
            fan(s,{3,17,33},step?3:2,71);
            center(s,139,step?"5 + 6 + 9 = 20":"5 + 6 = 11",gold);
            if(step==0) {
                one="21を こえずに 21に ちかづけよう";
                two=wrong?"11で とまると あいてに まけそう":"いま 11。つぎが 10でも だいじょうぶ";
                action="A  1まい ひく";
            } else if(step==1) {
                one="20！ 21まで あと 1 だね";
                two=wrong?"2でも 22。21を こえたら まけだよ":"もう ひかずに とめるのも てだよ";
                action="B  ここで とめる";
            } else {
                one="あいては 10 と 8 で 18";
                two="20 の きみが かち！ 1てん ゲット";
                action="A  つぎへ";
            }
        } else if(game==Poker) {
            Hand h=examples[2].cards;
            if(step) h[4]=31;
            fan(s,h,5,74,!step && marked?4:-1);
            if(!step) art::drawArrow(s,33+cursor*42,135,2,gold);
            center(s,148,roles[score(h)[0]],gold);
            if(!step) {
                one="7 と 4 が 2まいずつ。これが ツーペア";
                two=wrong?"ペアを のこして 2 だけ かえよう":marked?"ういた ふだだけが かわるよ":"2 だけ なかまが いないね";
                action=marked?"B  こうかん":cursor==4?"A で 2 に マーク":"←→ で 2 へ   A で えらぶ";
            } else if(step==1) {
                one="7 が 3まい、4 が 2まい！ つよいね";
                two="2てんしょうぶに さそう？ ようすを みる？";
                action="A ベット   B チェック";
            } else if(step==2) {
                one="あいてが 2てんしょうぶに さそったよ";
                two=wrong?"おりると 1てん まけ。いまは つよいよ":"つよい やくを しんじて のってみよう";
                action="A  2てんで しょうぶ";
            } else {
                one=bet?"あいても 2てんしょうぶに のったよ":"ふたりとも 2てんで しょうぶ！";
                two="あいては ワンペア。きみが 2てん ゲット";
                action="A  つぎへ";
            }
        } else {
            bool first=step==0;
            bool reveal=wrong || step==2;
            card(s,46,71,first?2:24);
            card(s,154,71,reveal?(first?24:31):-1);
            center(s,93,reveal?(first?"<":">"):"?",gold,2);
            center(s,140,reveal?(first?"4 < K":"K > 7"):(first?"4":"K"),gold);
            if(step==0) {
                one="つぎは 4 より たかい？ ひくい？";
                two=wrong?"つぎは K だった！ 4 より たかいよ":"2 が いちばん ひくく A が たかい";
                action="A たかい   B ひくい";
            } else if(step==1) {
                one="K だったね！ つぎは K と くらべよう";
                two=wrong?"つぎは 7。K より ひくいよ":"K より たかいのは A だけ";
                action="A たかい   B ひくい";
            } else {
                one="7 は K より ひくい。せいかい！";
                two="おなじ すうじなら ひきわけだよ";
                action="A  つぎへ";
            }
        }
        center(s,170,one);center(s,193,two,wrong?pink:mint);
        panel(s,226,action,true);
        center(s,261,"れんしゅうようの ふだです");
    }
};
}
