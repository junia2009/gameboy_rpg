#include "game.h"
#include "summit.h"
#include "scenery.h"
#include "../../core/cart_registry.h"

namespace uri::pin {
namespace {
void water(Screen& s,int area,int t){
    s.gradientV(0,0,240,288,deep[area],sea[area]);
    for(int i=0;i<95;i++){
        int x=(i*53+t/5)%251-8,y=22+(i*i*17+i*29)%258;
        s.hline(x,y,3+i%7,mix(sea[area],shine[area],4));
        if(i%5==0)star(s,x,y,2+t/20%2,shine[area]);
    }
}
void landscape(Screen& s,int area,int t,const Save& save){
    s.gradientV(0,0,240,94,area==2?navy:deep[area],area==2?rose:shine[area]);
    disk(s,183,55,24,gold);disk(s,183,54,21,white);
    for(int i=0;i<5;i++){
        int x=(i*57+t/9)%288-26,y=37+i*11;
        disk(s,x,y,6,white);disk(s,x+9,y-2,8,white);s.fillRect(x-10,y,36,6,white);
    }
    for(int i=0;i<3;i++){
        int x=43+i*73,y=89-i%2*8;
        for(int j=0;j<36;j++)s.hline(x-j,y-33+j,j*2+1,j<7?white:deep[area]);
    }
    s.fillRect(0,91,240,4,shine[area]);
    for(int j=-26;j<=26;j++){
        int w=int(103*std::sqrt(1-j*j/676.f));
        s.hline(120-w,135+j,2*w,deep[area]);
        s.hline(120-w,131+j,2*w,brown);
        s.hline(120-w,126+j,2*w,gold);
        s.hline(120-w,121+j,2*w,j>19?leaf:mint);
    }
    for(int i=0;i<3;i++){
        int x=56+i*64,y=123-(i%2)*13;
        if(save.site(area)&(1<<i))house(s,x,y,i,t);
        else{
            s.fillRect(x-3,y-15,6,17,brown);
            for(int k:{-1,1}){
                disk(s,x+k*6,y-13,7,leaf);disk(s,x+k*5,y-16,5,mint);
            }
            disk(s,x,y-14,3,gold);
        }
        int n=save.local(area);
        if(i<n)pet(s,x+14,y+6,save.resident(area,(t/180+i)%n),1,t+i*22);
    }
    s.blit(art::uribo(t/18%2),99,119,{.scale=2});
}
void strip(Screen& s,int y,string msg,Color color=white){
    s.roundRect(7,y-6,226,21,navy,deep[0]);mid(s,y,msg,color);
}
constexpr Color badge[]={sky,mint,violet,gold};
string numberLabel(int n){
    return string("No.")+(n<10?"00":n<100?"0":"")+to_string(n);
}
void portrait(Screen& s,int x,int y,int id,int t){
    int r=rarity(id);
    if(r==3)for(int i=0;i<12;i++){
        float a=t*.018f+i*.5235988f;
        float u=std::cos(a),v=std::sin(a);
        bar(s,{{x+u*46,y+v*42},{x+u*99,y+v*55}},2,sea[numberOf(id)/perIsland]);
        star(s,x+u*99,y+v*55,4+(t/9+i)%4,i%2?gold:white);
    }
    disk(s,x,y,60,navy);disk(s,x,y,57,badge[r]);disk(s,x,y,54,deep[numberOf(id)/36]);
    for(int j=0;j<4+4*r;j++){
        float a=j*2.4f+t*.016f;
        int radius=46+(j%3)*8;
        star(s,x+radius*std::cos(a),y+radius*std::sin(a),2+(t/10+j)%3,j%2?white:badge[r]);
    }
    pet(s,x,y+int(2*std::sin(t*.06f)),id,4,t);
}
void album(Screen& s,const Game& g){
    const auto& save=g.save;
    int a=g.choice/perIsland,first=g.choice/9*9,id=idAt(g.choice),r=rarity(id);
    int lv=save.level[id];
    bool known=save.seen[id] || lv;
    water(s,a,g.t);
    s.fillRect(0,0,240,23,navy);
    mid(s,7,islands[a],white,1,61);
    mid(s,7,to_string(save.local(a))+"/36",mint,1,143);
    mid(s,7,to_string(save.count())+"/108",gold,1,205);
    auto hint=[&]()->string{
        if(!save.open(a))return "まえの しまの ボスを たおそう";
        if(r==3){
            if(!(save.cleared&(1<<a)))return "このしまの ボスに かとう";
            return "でんせつまで あと "+to_string(25-save.visit[a].drought)+"かい いない";
        }
        return r?"うえの まと 3つで チャンス！":"この しまの ひかる まとを ねらおう";
    };
    if(g.bookDetail){
        mid(s,31,numberLabel(g.choice+1)+"    "+ranks[r],badge[r]);
        if(known)portrait(s,120,106,id,g.t);
        else{
            disk(s,120,106,57,navy);disk(s,120,106,53,deep[a]);
            mid(s,89,"?",badge[r],4);
        }
        mid(s,177,known?species(id).name:"？？？",white,2);
        mid(s,202,lv?string("Lv.")+to_string(lv)+"    "+talents[id%3]+" x"+to_string(lv):
            known?"であった！ つぎは なかまに":"まだ であっていないよ",badge[r]);
        strip(s,226,g.notice?g.note:lv?species(id).note:hint(),mint);
        mid(s,249,lv?(id==save.pal?"★ いまの あいぼう":"A  あいぼうに する"):"L R  ページきりかえ",gold);
        mid(s,269,"← → つぎへ    B いちらん",white);
        return;
    }
    mid(s,29,"L  ←     "+to_string(first/9+1)+" / 12     →  R",white);
    for(int k=0;k<9;k++){
        int j=first+k,v=idAt(j),x=47+(k%3)*73,y=66+(k/3)*53;
        bool chosen=j==g.choice;
        Color c=badge[rarity(v)];
        s.roundRect(x-34,y-25,68,51,chosen?gold:navy,chosen?white:sea[a]);
        s.roundRect(x-31,y-22,62,45,chosen?deep[a]:navy,c);
        if(save.level[v]||save.seen[v])pet(s,x,y-3,v,1,g.t+v*2);
        else mid(s,y-10,"?",c,2,x);
        for(int u=0;u<=rarity(v);u++)star(s,x-22,y-14+u*8,3,c);
        if(v==save.pal)star(s,x+21,y-12,5,mint);
        else if(save.level[v])mid(s,y-15,to_string(save.level[v]),white,1,x+22);
        mid(s,y+11,numberLabel(j+1),c,1,x);
    }
    mid(s,204,string(ranks[r])+"   "+(known?species(id).name:"？？？"),badge[r]);
    mid(s,221,lv?string("Lv.")+to_string(lv)+"   "+talents[id%3]:hint(),white);
    strip(s,245,"A くわしく   SELECT しまきりかえ",mint);
    mid(s,268,"↑↓←→ えらぶ    B もどる");
}
void ball(Screen& s,int x,int y){
    disk(s,x+1,y+2,6,navy);disk(s,x,y,5,sky);disk(s,x,y-1,4,white);disk(s,x-2,y-2,1,sky);
}
void harbor(Screen& s,const Game& g){
    int t=g.t;
    bool open=g.table.harbor;
    for(int d:{-1,1}){
        int x=120+d*24;
        s.roundRect(x-4,109,9,29,brown,navy);
        for(int y:{110,122,134})s.fillRect(x-3,y,7,4,white);
        disk(s,x,108,6,navy);
        disk(s,x,108,4,open?mint:g.meter?gold:rose);
        if(open)star(s,x,108,5+t/10%2,white);
    }
    if(open){
        disk(s,120,121,22,t/10%2?gold:white);
        disk(s,120,121,19,deep[0]);
        if(g.bossNext()){
            disk(s,120,121,16,violet);
            for(int d:{-1,1}){
                disk(s,120+d*12,109,5,rose);
                disk(s,120+d*6,121,4,white);
                disk(s,120+d*6,121,2,navy);
                bar(s,{{120.f+d*10,114},{120.f+d*2,117}},1,navy);
            }
            s.hline(117,129,7,navy);
        }
        else pet(s,120,121+t/14%2,g.nextFriend(),2,t);
    }else{
        s.roundRect(97,112,47,18,brown,navy);
        for(int i=99;i<144;i+=6)s.vline(i,114,14,navy);
    }
    for(int j=0;j<3;j++){
        int y=163-(t/4+j*7)%21;
        for(int i=-6;i<=6;i++)s.vline(120+i,y+std::abs(i)/2,2,open?gold:mint);
    }
}
void board(Game& g,Screen& s){
    int area=g.area,t=g.t;
    auto& tab=g.table;
    field(s,area,t,tab,g.meter*2>=g.goal() || tab.burst);
    // Recessed apron below the playfield, with lit lane markers.
    for(int side:{-1,1}){
        for(int i=0;i<6;i++){
            int x=120+side*(64+i*9),y=228-6*i;
            s.vline(x,y+11,258-y,deep[area]);
            s.fillRect(x-2,y+11,5,4,(t/10+i)%6==0?gold:sea[area]);
        }
    }
    for(int j=0;j<6;j++){
        Edge e=rails[j];bar(s,e,j<4?5:6,navy);bar(s,e,j<4?3:4,j<4?sea[area]:rose);
        bar(s,e,1,j<4?shine[area]:white);
    }
    for(int i=0;i<3;i++){
        int x=i==2?120:i?207:33,y=i==2?201:154;
        if(g.save.site(area)&(1<<i))house(s,x,y,i,t);
        else if(i<2)star(s,x,y-7,7,shine[area]);
    }
    for(int i=0;i<4;i++){
        if(!area && i==3){
            harbor(s,g);
            if(tab.harbor)continue;
        }
        V p=tab.bumper(area,i);
        if(area && tab.harbor && i==Table::gateIndex(area)){
            disk(s,p.x,p.y+2,21,navy);disk(s,p.x,p.y,19,t/8%2?mint:gold);
            disk(s,p.x,p.y,16,deep[area]);
            if(g.bossNext()){
                disk(s,p.x,p.y,14,violet);
                for(int d:{-1,1}){
                    disk(s,p.x+d*6,p.y,4,white);disk(s,p.x+d*6,p.y,2,navy);
                    bar(s,{{p.x+d*10,p.y-7},{p.x+d*2,p.y-3}},1,navy);
                }
                s.hline(p.x-3,p.y+7,7,navy);
            }
            else pet(s,p.x,p.y+t/14%2,g.nextFriend(),2,t);
            for(int d:{-1,1})mid(s,p.y-5,d==1?"←":"→",white,1,p.x+d*27);
            continue;
        }
        targetArt(s,area,i,p.x,p.y,t,tab.flash[i]);
    }
    s.roundRect(56,168,128,15,navy,deep[area]);
    for(int i=0;i<g.goal();i++)star(s,120+(2*i+1-g.goal())*6,175,5,i<g.meter?gold:deep[0]);
    if(g.combo>1)mid(s,188,"x"+to_string(g.combo),gold,1,(g.save.site(area)&4)?86:120);
    for(int i=0;i<2;i++){
        Edge e=Table::bat(i,tab.lift[i]);
        drawPaddle(s,e,i,0);
        mid(s,246,i?"A":"B",white,1,e.a.x);
    }
    if((g.guard && g.page==Live) || g.rescue){
        s.hline(97,260,46,mint);if(g.page==Live)mid(s,245,"+",mint);
    }
    if(g.guard && g.page==Live)s.fillRect(99,263,42*g.guard/(240+120*g.save.skill(0)),2,gold);
    if(g.page==Ready){
        mid(s,191,to_string(area+1)+"-"+to_string(tab.layout+1),white,1,(g.save.site(area)&4)?87:120);
        s.roundRect(84,226,72,8,navy,white);
        s.fillRect(86,228,g.charge*68/48,4,g.charge==48?mint:gold);
        if(g.charge==48)mid(s,245,"MAX",mint);

    }
    rescueLamps(s,tab,area);
    if(tab.burst>110 && !tab.waiting){
        for(int i=0;i<18;i++){
            int x=16+(i*37)%208,y=163-(150-tab.burst)*(1+i%3);
            star(s,x,y,2+(i%3),i%2?white:gold);
        }
    }
    int offset=int(tab.camera+.5f);
    if(offset)upperField(s,tab,area,offset);
    if(!area){
        tideRails(s,tab,offset);
        if(offset>30)deck(s,tab,offset);
    }else transit(s,area,tab,offset);
    if(tab.slide && tab.chestFx<=62){
            for(int r:{7,5,3})for(int i=0;i<=62;i++){
                V p=tab.waterfall(i/62.f);
                disk(s,p.x,p.y+offset,r,r==7?deep[area]:r==5?shine[area]:sea[area]);
            }
            for(int i=tab.clock%6;i<=62;i+=6){
                V p=tab.waterfall(i/62.f);
                disk(s,p.x,p.y+offset,2,white);
            }
        }
    if(tab.launcher || (g.page==Ready && g.charge==48)){
        for(int i=1;i<=52;i+=2){
            V p=express(i);disk(s,p.x,p.y+offset,2,gold);
        }
    }
    if(!tab.ride && g.page==Live){
        for(int i=4;i>=0;i--){
            V p=tab.trail[i];
            if(p.y+offset>24 && p.x>0)disk(s,p.x,p.y+offset,3-i/2,i<2?sky:deep[0]);
        }
    }
    if(tab.ride)for(int i=2;i<=8;i+=2){
        V p=wavePath(tab.side,std::max(0,tideStep(tab.ride)-i));disk(s,p.x,p.y+offset,5-i/2,gold);
    }
    disk(s,tab.ball.x,tab.ball.y+offset,7,navy);
    ball(s,tab.ball.x,tab.ball.y+offset);
    s.fillRect(0,0,240,23,navy);
    for(int i=0;i<g.balls;i++)ball(s,11+i*13,11);
    mid(s,6,to_string(g.points),white,1,109);
    star(s,179,11,6,gold);mid(s,6,to_string(g.save.stars),gold,1,210);
    s.fillRect(0,264,240,24,navy);
    s.vline(4,31,222,deep[0]);s.fillRect(2,246-offset*215/rise,5,7,gold);
    if(g.page==Ready)strip(s,272,g.notice?g.note:tab.harbor && !g.charge?"Aで はっしゃ！ ひかる まとへ":g.charge==48?"はなすと うえの だいへ！":"A ためて はなす   MAXで うえへ  B しま",gold);
    else if(tab.waiting)strip(s,272,area==1?"ひかる はなへ！ B ひだり  A みぎ":"きいろで A か B！ いわを こわせ",gold);
    else if(tab.travel)strip(s,272,area==1?"つたに のって はなの もとへ！":"トロッコ はっしゃ！",mint);
    else if(tab.harbor && !g.bossNext() && offset<65 && rarity(g.nextFriend())>0 && !tab.slide)
        strip(s,272,string(ranks[rarity(g.nextFriend())])+"！ ひかる まとを ねらえ！",badge[rarity(g.nextFriend())]);
    else if(tab.mouth)strip(s,272,"まとを えらんで A か B で ふんしゃ！",mint);
    else if(tab.bridge || tab.fork)strip(s,272,"そらの レール！ クジラの もとへ",gold);
    else if(tab.ride && tab.ride<=splitFrame)strip(s,272,"A か B で うえの レールへ！",mint);
    else if(area && tab.chestFx)strip(s,272,area==1?"はなの しずく！ +5000":"ほのおの ほうせき！ +5000",gold);
    else if(area && tab.saveFx)strip(s,272,tab.crab?"なかまが まもってくれるよ！":"なかまが たすけた！",mint);
    else if(area && tab.successFx)strip(s,272,area==1?"せいかい！ まとが てんとう":"だいせいこう！ まとが てんとう",gold);
    else if(area && tab.harbor && offset<65)strip(s,272,"ひかる まとに あてよう！",gold);
    else if(tab.saveFx && !tab.crab)strip(s,272,"シオガニが たすけた！",gold);
    else if(tab.saveFx && tab.crab)strip(s,272,tab.chestFx?"たからばこ！ +5000":"シオガニが まもってくれるよ！",gold);
    else if(!area && (tab.spin[0]>25 || tab.spin[1]>25))strip(s,272,"かざぐるま！ かいの ランプを ともそう",mint);
    else if(tab.harbor && offset<65)strip(s,272,g.bossNext()?"みなとに ボス！ まんなかを ねらえ":"みなとが ひらいた！ まんなかを ねらえ",gold);
    else if(tab.prize && tab.prize>65)strip(s,272,"+3000  ★ +8  レアの チャンス！",gold);
    else if(offset>65){
        const char* labels[]={"かいぞくせん","ワープのはな","ほのおのくるま"};
        if(tab.treasure)strip(s,272,area==1?"はなに とびこもう！":area==2?"ひのたまを ねらえ！":"まんなかの たからばこを ねらえ！",gold);
        else if(tab.harbor)strip(s,272,"↓ したの ひかる まとを ねらえ！",gold);
        else strip(s,272,string(labels[area])+"   1 2 3 を ともそう",mint);
    }
    else if(tab.burst>85)strip(s,272,area==0?"ビッグウェーブ！ +500":area==1?"きのこジャンプ！ +500":"ふんか！ +500",gold);
    else if(!area && !tab.crab && tab.clock/150%2)strip(s,272,"かいを 3つ ともすと シオガニが おたすけ",mint);
    else if(!area)strip(s,272,"さゆうの なみで ★ +2   まんなかで うえへ",mint);
    else if(area && tab.clock%300<155)strip(s,272,area==1?"うごく きのこを ねらおう！":tab.openVent()?"まんなかの ふんかこうを ねらえ！":"↑ の いわで トロッコに のろう",gold);
    else strip(s,272,g.meter==g.goal()-1?"あと 1かいで なかまに チャンス！":
        g.nudge?"B ひだり   A みぎ   START ポーズ":"B ひだり   A みぎ   ↑ ゆらす",mint);
}
constexpr const char* games[]={"ひかりを とめて","なかまキャッチ","かくれんぼ","あらしの ばんにん","まねっこダンス","ほしのリズム","いわを よけろ"};
constexpr const char* tips[]={"きいろの なかで A","←→ で かごを うごかそう","でた ばしょを ← A → で おす","←→ で ねらって A で はっしゃ","おぼえた とおりに ← A →","わくに かさなったら A","←→ で いわの ない みちへ"};
void drawBoss(Screen& s,int x,int y,int area){
    disk(s,x,y,41,navy);disk(s,x,y,37,area==0?violet:area==1?leaf:rose);
    for(int k:{-1,1}){
        disk(s,x+k*30,y-29,12,area==0?rose:gold);disk(s,x+k*14,y-1,9,white);
        disk(s,x+k*14,y,5,navy);bar(s,{{float(x+k*24),float(y-18)},{float(x+k*5),float(y-10)}},3,navy);
    }
    s.fillRect(x-7,y+17,15,4,navy);
}
void trialDraw(Game& g,Screen& s){
    mid(s,14,games[g.kind],gold,2);
    s.roundRect(19,38,202,8,navy,white);s.fillRect(21,40,198*g.timer/g.limit,4,mint);
    int t=g.t;
    if(!g.kind){
        pet(s,120,105,g.target,3,t);
        s.roundRect(20,164,200,22,navy,white);s.fillRect(g.spot()-23,166,47,18,gold);
        ball(s,g.cursor(),174);
    }else if(g.kind==1){
        pet(s,g.fallingX(),g.fallingY(),g.target,1,t);
        s.roundRect(g.player-21,202,43,14,brown,gold);
        s.fillRect(g.player-22,201,45,4,gold);
        s.blit(art::uribo(t/12%2),g.player-10,213);
    }else if(g.kind==2){
        for(int i=0;i<3;i++){
            int x=48+i*72;
            disk(s,x,145,26,navy);
            if(i==g.hole() && !g.delay)pet(s,x,127,g.target,2,t);
            mid(s,183,i==0?"←":i==1?"A":"→",gold,2,x);
        }
    }else if(g.kind==4){
        bool demo=g.elapsed<144;
        mid(s,65,demo?"おぼえよう":"おなじ じゅんばんで おそう",gold);
        for(int i=0;i<3;i++){
            int x=48+72*i;
            bool active=demo && g.elapsed%48<37 && g.sequence(g.elapsed/48)==i;
            disk(s,x,141,29,active?gold:navy);
            pet(s,x,active?119:141,i==1?g.target:g.area*3+i,2,t);
            mid(s,187,i==1?"A":i?"→":"←",white,2,x);
        }
    }else if(g.kind==5){
        pet(s,120,103,g.target,3,t);
        s.hline(12,182,216,white);
        disk(s,70,182,24,g.delay?gold:mint);disk(s,70,182,20,navy);
        for(int i=0;i<2;i++){
            int x=70+2*(46-g.elapsed%60)+i*120;
            if(x<232)star(s,x,182,11,gold);
        }
    }else if(g.kind==6){
        for(int x:{48,120,192}){
            s.roundRect(x-28,55,56,171,x==g.drift()?brown:deep[g.area],white);
        }
        int y=62+2*(g.elapsed%76);
        disk(s,g.drift(),y,16,navy);disk(s,g.drift(),y,13,violet);
        pet(s,g.player,192,g.target,2,t);
    }else{
        drawBoss(s,g.bossX(),101,g.area);
        if(g.delay>12)s.fillRect(g.player-2,110,5,94,gold);
        else for(int j=0;j<8;j++)s.vline(g.player,132+9*j,4,mint);
        disk(s,g.player,211,11,gold);s.fillRect(g.player-5,190,11,20,white);
    }
    mid(s,239,to_string(g.progress)+" / "+to_string(g.required()),white,2);
    strip(s,270,tips[g.kind],gold);
}
}
void Game::draw(Console&,Screen& s){
    if(page==Story)return opening.draw(s);
    water(s,area,t);
    string stock="★ "+to_string(save.stars);
    if(page==Home){
        landscape(s,area,t,save);
        s.roundRect(24,5,192,30,navy,gold);mid(s,12,title,gold,2);mid(s,37,save.visit[area].lucky?"★ レアの チャンス！":"ふしぎな しまの だいぼうけん",white);
        strip(s,164,string("←  ")+islands[area]+(save.cleared&(1<<area)?" ★":"")+"  →",mint);
        const char* entries[]={"ピンボール","しまを なおす","なかま ずかん","あそびかた"};
        for(int i=0;i<4;i++){
            bool sel=i==menu;int y=184+i*19;
            s.roundRect(37,y,166,18,sel?gold:navy,sel?white:sea[area]);
            s.text(120-Screen::textWidth(entries[i])/2,y+5,entries[i],sel?navy:white);
            if(sel)s.text(48,y+5,">",navy);
        }
        strip(s,270,notice?note:t/200%2?"SELECT おはなし    B もどる":
            stock+"   なかま "+to_string(save.count())+"/108",gold);
    }else if(page==Help){
        mid(s,18,"あそびかた",gold,2);
        const char* lines[]={"A はなすと はっしゃ  MAXで うえへ","B か ← で ひだりを はじく","A か → で みぎを はじく","↑ ゆらす   START ひとやすみ",
            "きんの ★ で うえへ。1 2 3 を ねらえ",
            area==0?"なみの とちゅうで A か B で そらへ":"★ まんたんで ひかる まとへ","ミニゲームで なかまを ふやそう","3にん そろえたら ボスせんへ","ボスに かつと つぎの しまへ","★ を あつめて しまを なおそう","ボスに かつと でんせつが でるよ"};
        for(int i=0;i<11;i++)mid(s,46+i*18,lines[i],i==4||i==9?gold:white);
        strip(s,267,"A / B もどる");
    }else if(page==Build){
        landscape(s,area,t,save);mid(s,12,"しまを なおす",white,2);strip(s,154,string(islands[area])+"   "+stock,gold);
        for(int i=0;i<3;i++)mid(s,177+i*19,string(i==choice?"> ":"  ")+buildings[i]+
            ((save.site(area)&(1<<i))?"   OK":"   ★ "+to_string(save.cost(i))),i==choice?gold:white);
        strip(s,239,notice?note:perks[choice],mint);mid(s,268,"↑↓ えらぶ  A たてる  B もどる");
    }else if(page==Book){
        album(s,*this);
    }else if(page==Ready || page==Live)board(*this,s);
    else if(page==Pause){
        mid(s,81,"PAUSE",gold,2);mid(s,126,"A つづける");mid(s,151,"B しまに もどる");
        mid(s,188,"★ と なかまは のこるよ",mint);
    }else if(page==Trial)trialDraw(*this,s);
    else if(page==Over){
        landscape(s,area,t,save);mid(s,12,"おかえり！",gold,2);
        mid(s,164,"SCORE "+to_string(points),white,2);mid(s,192,"BEST "+to_string(save.best),mint);
        mid(s,217,"★ +"+to_string(earned)+"   なかま "+to_string(save.count())+"/108");
        strip(s,263,"A しまを なおす    B もどる",gold);
    }else{
        bool intro=page==Intro,boss=kind==3;
        bool firstRescue=!boss && target==0 && !save.level[0];
        bool welcome=!intro && won && newFriend && target==0;
        mid(s,26,intro?games[kind]:welcome?"ただいま！":won?"やったね！":"おしい！",gold,2);
        disk(s,120,117,59,deep[area]);disk(s,120,117,55,sea[area]);
        if(!boss){
            portrait(s,120,116,target,t);
            s.roundRect(54,45,132,16,navy,badge[rarity(target)]);
            mid(s,49,string(ranks[rarity(target)])+"  "+numberLabel(numberOf(target)+1),badge[rarity(target)]);
        }
        else drawBoss(s,120,117,area);
        mid(s,188,boss?"あらしの ばんにん":species(target).name,white,2);
        if(intro){
            mid(s,218,tips[kind]);mid(s,236,firstRescue?"3かい とめて ぼくを みつけて！":boss?"5かい あてよう":to_string(required())+"かい せいこうで なかまに！",mint);
        }else{
            mid(s,216,!won?"また チャレンジしよう":boss?unlocked?(area==2?"ぜんぶの しまを すくった！":"つぎの しまが ひらいた！"):"ボスに かった！":
                newFriend?"なかまに なった！":"なかよし Lv."+to_string(save.level[target]),mint);
            mid(s,235,welcome && !(save.site(0)&1)?"★ +4  しまを なおす → とうだい":
                won?(boss?(unlocked?"★ +8   でんせつ かいきん！":"★ +8"):"★ +4"):"★ +1",gold);
        }
        strip(s,265,intro?"A スタート   B スキップ":"A ピンボールへ",gold);
    }
}
namespace {
struct Cart final:Cartridge {
    std::string_view title() const override{return pin::title;}
    std::string_view description() const override{return "ふしぎな しまの\nだいぼうけん";}
    const Sprite& label() const override{
        static const auto sprite=Sprite::fromArt({
            "000000000000000000","001111111111111100","011222222222222110","012233222222332210",
            "012344322553443210","012344325555343210","012233222552332210","012222222222222210",
            "012255222222552210","012225522225522210","011222552255222110","001111111111111100",
            "000000000000000000"},Pal{navy,sky,deep[0],gold,rose,white});return sprite;
    }
    std::unique_ptr<Scene> boot() override{return std::make_unique<Game>();}
};
std::unique_ptr<Cartridge> make(){return std::make_unique<Cart>();}
URI_REGISTER_CARTRIDGE(90,"pinball",make);
}
}
