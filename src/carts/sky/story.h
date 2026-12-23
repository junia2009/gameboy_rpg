#pragma once
#include "art.h"
#include "checkpoint.h"

namespace uri::sky {
inline constexpr auto storyKey="sky.story.v1";
enum Voice { Nagi, Rin, Yui, Tower };
struct Line { Voice who; const char *first,*second; };
struct Chapter { const char* title; Line lines[3]; };
inline constexpr Chapter chapters[]={
    {"かえりみちの うた",{
        {Yui,"ナギ、きこえる？  いまから","おねえちゃんの まねを して。"},
        {Nagi,"このこえ…… ユイねえ？","3ねんまえに きえた はずの。"},
        {Rin,"こちら かんせいの リン。","うみの うえに おんせいログだよ。"}}},
    {"ふたつの あしおと",{
        {Nagi,"かえりみちは ふたりで うたった。","わたしが まいごに ならないように。"},
        {Rin,"へんだな。この こうじょう、","きのうから ずっと おなじ リズム。"},
        {Nagi,"これ、ねえちゃんの あしおとだ。","わたしの ぶんだけ あいてる。"}}},
    {"おくれてきた へんじ",{
        {Rin,"さっきの こえ、ろくおんだよ。","そうしんびは 3ねんまえ。"},
        {Nagi,"じゃあ、へんじを しても……",""},
        {Tower,"……ナギ。おそいよ。","きょうの そらは なにいろ？"}}},
    {"こおりの なか",{
        {Nagi,"しろいよ。うちの まどに はった","こおりと おなじ。そっちは？"},
        {Tower,"イロ。イロ。イロ。","こたえが みつかりません。"},
        {Rin,"ユイの こえを つかってるのは","たいようとう ヘリオスだ。"}}},
    {"あかい うみ",{
        {Rin,"3ねんまえ、たいようの あらしが","このほしを のみこみかけた。"},
        {Rin,"ユイは ひとりで とうに のこり、","そらに バリアを はったんだ。"},
        {Nagi,"その バリアが いまは ひかりまで","さえぎってる。あさが こない。"}}},
    {"きえない めいれい",{
        {Tower,"さいごの めいれい。","わたしが もどるまで まもって。"},
        {Nagi,"ねえちゃん、まだ とうに いるの？","だったら どうして もどらないの？"},
        {Rin,"きゅうめいポッドを みつけた！","なかで だれかが ねむってる。"}}},
    {"かみなりの あいだ",{
        {Rin,"ポッドは とうの そとだ！","でも バリアに ひっかかってる。"},
        {Nagi,"ヘリオス！ そのひとを かえして！",""},
        {Tower,"かえす。かえりみち。","うたの つづきが わかりません。"}}},
    {"ちいさな ききて",{
        {Yui,"ナギ。このこにも おしえたよ。","まいごに ならない あのうた。"},
        {Rin,"このこって…… ヘリオスのこと？",""},
        {Nagi,"ずっと ひとりで まってたんだ。","あのうたの つづきを。"}}},
    {"よるの そこ",{
        {Rin,"ポッドを ひろった！ いきてる！","でも とうの ねつが あがってる。"},
        {Tower,"わたしが とまれば あさがくる。","わたしを こわして ください。"},
        {Nagi,"まって。きみの こえも わたしの","きたいに うつせるかも。うたが あれば。"}}},
    {"さいごの おと",{
        {Yui,"……ナギ？ ずいぶん おおきく","なったね。こえで わかるよ。"},
        {Nagi,"おかえり。ひとつ おねがい。","わたしと いっしょに うたって。"},
        {Yui,"うん。とうの からを こわそう。","あのこに とどくように。"}}},
    {"ふたりの あさ",{
        {Rin,"バリアが きえた。まちに ひかりが","もどってるよ、ナギ。"},
        {Yui,"このこが まもった そらだね。","……ヘリオス、きこえる？"},
        {Nagi,"へんじは ない。でも ふたりで","まいあさ あのうたを うたう。"}}},
    {"みっつめの こえ",{
        {Rin,"ポッドも きたいも ぶじだよ。","……あれ？ もうひとり いる？"},
        {Tower,"ナギ。こんどは こたえられるよ。","あさの そらは、きんいろ。"},
        {Yui,"おかえり、ヘリオス。","こんどは さんにんで かえろう。"}}}
};
inline constexpr const char* echoes[]={
    "まいごに なったら","ちいさく くちぶえ","ひとつは わたし","ふたつは あなた",
    "みっつめの おとは","そらの うえから","よるを こえて","ひかりを たどって",
    "きこえた こえと","いっしょに かえろう"
};
struct Story {
    bool enabled=false;
    int logs=0, saved=0, page=-1, ch=0, found=0;
    static constexpr int goal=6;
    static constexpr int drop=1370;
    int ending() const { return finale+1+(logs>=goal); }
    void begin(int chapter) { ch=chapter; page=0; found=0; }
    int px(int stage) const { return 48+(stage*53)%145; }
    int py(int tick) const { return 26+(tick-drop)*5/4; }
    bool update(const Flight& g) {
        if(!enabled) return false;
        if(found) --found;
        if(g.tick<drop || g.tick>drop+202 || logs!=saved || g.phase!=Flying) return false;
        if(std::abs(px(g.stage)-g.x)<17 && std::abs(py(g.tick)-g.y)<17) {
            ++logs; found=105; return true;
        }
        return false;
    }
    bool load(const std::string& data,Flight& f) {
        saved=logs=0; f={};
        if(!enabled) return decode(data,f);
        if(data.size()<3 || data[0]<'0' || data[0]>'9' || data[1]!=' ') return false;
        Flight temp;
        if(!decode(data.substr(2),temp) || data[0]-'0'>temp.stage) return false;
        saved=logs=data[0]-'0'; f=temp; return true;
    }
    void overlay(Screen& s,const Flight& g) const {
        int x=px(g.stage),y=py(g.tick);
        if(found) {
            s.roundRect(12,32,216,28,ink,ice);
            mid(s,36,"LOG "+std::to_string(logs)+" / 10",ice);
            mid(s,47,echoes[g.stage],white);
        } else if(g.tick>=drop-65 && g.tick<drop) {
            mid(s,37,"LOG  "+std::to_string(logs)+" / 10",ice);
            s.text(x-4,47,"↓",gold,ink);
        } else if(logs==saved && g.tick>=drop && y<=272) {
            s.roundRect(x-13,y-8,27,17,ink,ice);
            s.text(x-11,y-4,"LOG",white);
        }
    }
};
inline void comms(Screen& s,const Story& story,int t) {
    auto& chapter=chapters[story.ch];
    auto& line=chapter.lines[story.page];
    constexpr Color accents[]={ice,hex(0x7af599),hex(0xff9ab8),gold};
    constexpr const char* calls[]={"NAGI","RIN","YUI","HELIOS"};
    int who=line.who;
    Color a=accents[who];
    bool end=story.ch>finale;
    if(end) {
        s.gradientV(0,0,240,174,hex(0x362775),hex(0xff9556));
        for(int j=-31;j<=31;j++) {
            int r=int(std::sqrt(961-j*j));
            s.hline(120-r,138+j,2*r+1,gold);
        }
        for(int i=0;i<24;i++) s.fillRect(i*10,160-i*37%25,10,40,ink);
    }
    s.fillRect(0,0,240,21,ink);
    mid(s,6,end?"EPILOGUE":sectors[story.ch].name,gold);
    mid(s,30,chapter.title,white,2);
    s.roundRect(78,57,85,88,ink,a);
    for(int i=0;i<19;i++) {
        int h=2+int(10*std::abs(std::sin(t*.11f+i*.74f)*std::cos(t*.04f+i)));
        for(int d:{-1,1}) s.vline(120+d*(48+i*3),102-h,2*h,i%4?a:steel);
    }
    if(who==Tower) {
        for(int j=0;j<36;j++) {
            float angle=t*.02f+j*.17453f;
            s.fillRect(118+int(30*std::sin(angle)),99+int(30*std::cos(angle)),4,4,a);
        }
        s.roundRect(103,84,35,35,purple,a);
        s.roundRect(109,90,23,23,ink,white);
        s.fillRect(113,100,15,4,a);
    } else {
        Color hair=who==Rin?hex(0x176453):who==Yui?hex(0x9c435c):hex(0x3455a3);
        Color skin=hex(0xffd2aa);
        auto box=[&](int x,int y,int w,int h,Color c){s.fillRect(120+3*x,64+3*y,3*w,3*h,c);};
        box(-7,2,14,who==Yui?22:15,hair);
        box(-5,1,10,3,hair);
        box(-5,6,10,11,skin);
        box(-4,16,8,2,skin); box(-2,18,4,3,skin);
        box(-6,20,12,5,blue); box(-10,22,20,4,steel);
        box(-3,21,6,5,ink); box(-1,22,2,4,a);
        for(int d:{-1,1}) {
            box(d*7-1,9,3,6,steel); box(d*7,10,1,4,a);
            box(d*3-1,10,2,1,ink);
            if(t%150>6) { box(d*3-1,11,2,2,white); box(d*3,11,1,2,hair); }
        }
        for(int x=-5;x<=5;x++) box(x,4,1,3+(x+6+who*3)%4,hair);
        box(-5,4,6,1,a); box(-1,15,2,t%16<8?1:2,pink);
        box(6,15,1,2,steel); box(2,16,5,1,steel); box(2,16,2,1,a);
        if(who==Rin) {box(-5,8,10,1,ink);box(1,7,4,2,gold);}
    }
    s.roundRect(6,154,228,126,ink,a);
    s.text(16,165,calls[who],a);
    s.text(187,165,std::to_string(story.page+1)+" / 3",steel);
    s.text(16,186,line.first,white);
    s.text(16,202,line.second,white);
    s.hline(14,221,212,steel);
    mid(s,232,"LOG "+std::to_string(story.logs)+(end?" / 10":" / 10   6こで END ぶんき"),gold);
    mid(s,250,"A つぎ   START スキップ",a);
    mid(s,265,"B まえへ   SELECT ホーム",white);
}
}
