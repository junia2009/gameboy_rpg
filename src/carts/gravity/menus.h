#pragma once
#include "visuals.h"
#include "journal.h"

namespace uri::gravity::menus {
using namespace artwork;
constexpr const char* names[]={"ENDLESS","TIME ATTACK","PUZZLE","MISSION","ZEN","EXTREME"};
constexpr const char* goals[]={"20こ けそう","2れんさ しよう","1200てん とろう"};
constexpr const char* intro[]={"どこまで つづく？","180びょうで スコアしょうぶ","1てで ぜんぶ けそう",
    "おだいに チャレンジ","つまっても また あそべる","4てごとに みぎかいてん"};
constexpr const char* skins[]={"ORBIT","SUNSET","AURORA"};
constexpr const char* tips[][5]={
    {"おなじいろを 4つ つなげる","たて・よこだけ。ななめは NG","やじるしの ほうに はやおとし","A / B  みぎ・ひだり かいてん","SELECT  1かい キープ"},
    {"L / R  じゅうりょくを かえる","いまの2こも いっしょに おちる","4こ けすと 1かい かいふく","FEVER は 10びょう まわしほうだい","スコア 3ばい！ れんさで えんちょう"},
    {"5くみごとに とくべつな いし","B  まわりの 3x3 を けす","!  やじるしに そって 1れつ","+  ゲージを まんたんに","★  どのいろにも つながる"},
    {"X  となりを けすと とける","#  B または ! で こわせる","PUZZLE は キープ なし","EXTREME は L/R で じどうを うわがき","START  ポーズ / B で タイトル"}};
inline void guide(Screen& s,int page) {
    center(s,25,"HOW TO PLAY",mint,2);
    s.roundRect(8,68,224,147,ink,violet);
    for (int i=0;i<5;++i) center(s,82+i*26,tips[page][i],i?white:mint);
    for (int i=0;i<4;++i) s.fillRect(84+i*19,234,14,3,i==page?mint:violet);
    center(s,260,"← → ページ   B もどる",white);
}
inline void records(Screen& s,const Journal& j) {
    char b[64];
    center(s,16,"RECORDS",mint,2);
    s.roundRect(15,44,210,103,ink,violet);
    for (int i=0;i<ModeCount;++i) {
        s.text(27,54+i*15,names[i],dim);
        std::snprintf(b,sizeof b,"%07d",j.best[i]);
        s.text(153,54+i*15,b,white);
    }
    std::snprintf(b,sizeof b,"BLOCKS %d  CHAIN %d",j.cleared,j.chain);
    center(s,158,b,white);
    std::snprintf(b,sizeof b,"CLEAR %d  FEVER %d",j.perfects,j.fevers);
    center(s,173,b,white);
    std::snprintf(b,sizeof b,"BADGES  %d / 50",j.badges());
    center(s,196,b,mint);
    for (int i=0;i<10;++i) s.fillRect(41+i*16,211,13,4,i*5<j.badges()?mint:violet);
    std::snprintf(b,sizeof b,"←  %s  →",skins[j.skin]);
    center(s,231,b,white);
    center(s,249,"バッジ 2 / 5 で いろ かいほう",dim);
    center(s,269,"A バッジ   B もどる",white);
}
inline void achievements(Screen& s,const Journal& j,int row) {
    constexpr const char* labels[]={"BLOCKS","CHAIN","ALL CLEAR","FEVER","SHIFT","ENDLESS","TIME","EXTREME","STAGES","ZEN"};
    center(s,13,"BADGES",mint,2);
    char b[64];
    for (int i=0;i<10;++i) {
        int y=47+i*17;
        if (row==i) s.fillRect(14,y-4,212,16,violet);
        s.text(24,y,labels[i],white);
        for (int n=0;n<5;++n)
            s.text(134+n*17,y,n<j.tier(i)?"★":"☆",n<j.tier(i)?colors[3]:dim);
    }
    if (j.tier(row)==5) center(s,232,"COMPLETE!",colors[3]);
    else {
        std::snprintf(b,sizeof b,"%d / %d",j.value(row),j.goals[row][j.tier(row)]);
        center(s,232,b,mint);
    }
    center(s,263,"↑ ↓ えらぶ   B もどる",white);
}
inline void title(Screen& s,unsigned time,Mode mode,int level,const Journal& j) {
    orbit(s,time);
    logo(s,time);
    char b[64];
    s.roundRect(10,145,220,85,ink,violet);
    center(s,155,names[mode],mint,2);
    s.text(18,159,"←",white);
    s.text(214,159,"→",white);
    center(s,180,intro[mode],white);
    if (mode==Puzzle || mode==Mission) {
        bool won=j.wins&(1<<(level+(mode==Mission?3:0)));
        std::snprintf(b,sizeof b,"↑ %d / 3 ↓  %s",level+1,won?"CLEAR":"");
        center(s,197,b,dim);
        constexpr const char* hints[]={"よこに 4つ","R で ひだりへ","たてにして 2れんさ"};
        center(s,212,mode==Puzzle?hints[level]:goals[level],mint);
    } else {
        std::snprintf(b,sizeof b,"BEST  %07d",j.best[mode]);
        center(s,203,b,dim);
    }
    center(s,237,"A  START",time%60<45?mint:white,2);
    center(s,261,"SELECT あそびかた  R きろく",white);
    center(s,276,"B メニュー",dim);
}
}
