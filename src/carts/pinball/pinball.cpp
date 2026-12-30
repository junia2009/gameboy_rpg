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
void townMap(Screen&,int,int,const Save&,int);
void landscape(Screen& s,int area,int t,const Save& save){
    if(save.restored(area)>3){townMap(s,area,t,save,-1);return;}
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
string effect(int j,int r){
    string n=to_string(r);
    switch(j){
    case 0:return r==1?"おちても 1かい たすける":"きゅうさい + はじめの セーブ +"+to_string(r-1)+"びょう";
    case 1:return r==1?"バンパーの みが 2ばい":"み 2ばい  ヒット +"+to_string((r-1)*25)+"てん";
    case 2:return "ミニゲーム +"+to_string(r+2)+"びょう";
    case 3:return "のりものに のると ★ +"+n;
    case 4:return "ゆらせる までの じかん -"+n+"0%";
    case 5:return "しょうりで ★ +"+n;
    case 6:return "コンボ うけつけ +"+n+" / 3びょう";
    case 7:return "ジャックポットで ★ +"+to_string(2*r);
    case 8:return r==3?"さいしょから おたすけ！":"ランプ "+n+"こ てんとうで スタート";
    case 9:return "うえの ヒット +"+to_string(50*r)+"てん";
    case 10:return "ボスせん +"+n+"びょう";
    default:return "ヒットと しょうりの てん +"+n+"0%";
    }
}
void landmark(Screen& s,int x,int y,int a,int j,int r,int t){
    Color wall=a==0?white:a==1?hex(0xffcd88):hex(0xc2aedb);
    Color roof=a==0?rose:a==1?leaf:hex(0x81476f);
    Color trim=r==3?gold:r==2?sky:wall;
    int h=10+2*r;
    auto plank=[&](int u,int v,int w,int height,Color c){
        s.fillRect(u-1,v-1,w+2,height+2,navy);s.fillRect(u,v,w,height,c);
    };
    s.roundRect(x-17,y-3,35,7,deep[a],deep[a]);
    if(!r){
        for(int k=0;k<5;k++){
            int u=x-12+(k*7+j*5)%24,v=y-((k+2*j)%3+1)*4;
            s.roundRect(u-3,v-2,8,5,deep[a],navy);
        }
        if(j==0 || j==6 || j==10){
            plank(x-5,y-17,10,13,deep[a]);
            s.fillRect(x-5,y-21,5,5,deep[a]);s.vline(x+1,y-15,7,navy);
        }else if(j==1){
            for(int d:{-1,1})bar(s,{{float(x),float(y-13)},{float(x+9*d),float(y-13+7*d)}},2,brown);
        }else if(j==7||j==8){
            disk(s,x,y-9,7,navy);disk(s,x,y-9,5,violet);
            s.vline(x-1,y-14,6,navy);
        }else if(j%2){
            bar(s,{{float(x-12),float(y-10)},{float(x-2),float(y-19)}},1,brown);
            bar(s,{{float(x),float(y-18)},{float(x+8),float(y-14)}},1,brown);
        }
        plank(x-10,y-6,4,7,brown);plank(x+6,y-6,4,7,brown);
        plank(x-12,y-10,24,6,hex(0x916055));
        for(int i=-8;i<11;i+=6)s.hline(x+i,y-8,3,wall);
        if(a==2){star(s,x-11,y-2,4,rose);star(s,x-7,y-1,3,gold);}
        else{disk(s,x-13,y,3,leaf);disk(s,x-10,y-2,2,mint);}
        return;
    }
    if(j<3){
        house(s,x,y,j,t);
        if(r>=2){
            for(int d:{-1,1}){
                plank(x+d*10-2,y-8,5,8,wall);
                disk(s,x+d*10,y-9,3,roof);
            }
            if(j==0)for(int k=7;k<=21;k++)s.vline(x+(t%120<60?k:-k),y-21-k/6,2+k/3,gold);
        }
    }else if(j==3){
        for(int k=-15;k<=15;k++){
            int b=y-6+(a==1?(225-k*k)/53:0);
            s.vline(x+k,b,5,k%4?brown:navy);
            s.pset(x+k,b-6,trim);
            if(k%7==0)s.vline(x+k,b-6,6,navy);
        }
        for(int d:{-1,1})plank(x+13*d-1,y-15,3,17,brown);
        if(a!=1){
            int u=x+int(6*std::sin(t*.05f));
            s.roundRect(u-7,y-12,15,6,roof,navy);
            if(!a){
                s.vline(u,y-24,13,navy);
                for(int k=1;k<10;k++)s.hline(u+1,y-23+k,k,white);
            }else for(int d:{-1,1})disk(s,u+d*4,y-6,2,navy);
        }
    }else if(j==8){
        for(int k=-2;k<=2;k++){
            int u=x+k*6,b=y-5-(2-std::abs(k))*4;
            s.vline(u,b,14-std::abs(k)*4,leaf);
            if(a==1){
                for(int d:{-1,1}){disk(s,u+d*2,b,2,rose);disk(s,u,b+d*2,2,white);}
                disk(s,u,b,2,gold);
            }else if(a==2)star(s,u,b,4+r,k%2?violet:sky);
            else{disk(s,u,b,5,violet);disk(s,u,b-2,3,white);s.hline(u-4,b+1,9,rose);}
        }
    }else if(j==10 && a==1){
        plank(x-5,y-h,10,h,brown);
        for(int k=-1;k<=1;k++){
            disk(s,x+8*k,y-h-5+std::abs(k)*5,9,navy);
            disk(s,x+8*k,y-h-6+std::abs(k)*5,8,leaf);
            disk(s,x+8*k,y-h-9+std::abs(k)*5,5,mint);
            star(s,x+8*k,y-h+2,3,gold);
        }
    }else{
        int w=j==6?6:11;
        plank(x-w,y-h,2*w+1,h,wall);
        plank(x-2,y-7,5,7,brown);
        if(j==10)for(int d:{-1,1}){
            plank(x+d*13-3,y-h-5,7,h+5,trim);
            for(int q=0;q<7;q++)s.hline(x+d*13-q,y-h-11+q,1+2*q,roof);
        }
        if(j==7){
            disk(s,x,y-h,10,navy);disk(s,x,y-h,9,a==2?rose:sky);
            star(s,x,y-h,6,gold);
            bar(s,{{float(x+4),float(y-h-3)},{float(x+12),float(y-h-10)}},2,navy);
            disk(s,x+12,y-h-10,3,trim);
        }else{
            for(int k=0;k<9;k++){
                int v=(w+3)*(k+1)/9;
                s.hline(x-v-1,y-h-8+k,2*v+3,navy);
                s.hline(x-v,y-h-8+k,2*v+1,k%4==2?trim:roof);
            }
        }
        if(j==4){
            plank(x+6,y-h-11,4,10,brown);
            for(int k=0;k<3;k++)disk(s,x+9+k,y-h-13-(k*4+t/6)%10,2,white);
        }
        if(j==5||j==11){
            for(int k=-3;k<=3;k++)s.fillRect(x+4*k-1,y-h,4,5,k%2?white:rose);
            for(int k=-2;k<=2;k++)disk(s,x+k*5,y-3,2,k%2?gold:mint);
        }
        if(j==6){
            disk(s,x,y-h+2,6,navy);disk(s,x,y-h+2,5,white);
            s.vline(x,y-h-2,5,navy);s.hline(x,y-h+2,4,navy);
        }
        if(j==9)pet(s,x,y-10,a*3+1,1,t);
        if(r>1)for(int d:{-1,1})s.fillRect(x+d*7-1,y-6,3,4,gold);
    }
    if(r>=2){
        for(int d:{-1,1}){
            s.vline(x+d*15,y-7,8,navy);
            disk(s,x+d*15,y-7,3,navy);disk(s,x+d*15,y-7,2,(t/18+j)%2?gold:white);
        }
    }
    if(r==3){s.vline(x+14,y-24,20,navy);s.fillRect(x+15,y-24,6,4,rose);star(s,x+14,y-25,3,gold);}
}
void townMap(Screen& s,int area,int t,const Save& save,int focus=-1){
    bool festival=save.stage(area,11)>0;
    int done=save.restored(area);
    s.gradientV(0,0,240,164,festival?navy:deep[area],festival?violet:shine[area]);
    disk(s,197,47,16,festival?white:gold);
    if(festival)disk(s,191,42,14,deep[area]);
    for(int j=0;j<7;j++){
        int x=j*39+4,b=46+(j*31)%25;
        for(int k=0;k<45;k++)s.hline(x-k,b+k,2*k+1,k<9?white:deep[area]);
    }
    if(!festival)for(int i=0;i<4;i++){
        int x=(i*74+t/7)%270-15,b=44+7*(i%3);
        if(area==0){
            s.hline(x-10,b,21,white);disk(s,x,b-2,4,white);
            disk(s,x-5,b-1,3,white);
        }else if(area==1){
            disk(s,i*72,b+6,14,leaf);disk(s,i*72-2,b,10,mint);
        }else{
            for(int k=0;k<4;k++)star(s,x+k*11,b+14-(t/5+k*7)%24,2,k%2?gold:rose);
        }
    }
    if(festival)for(int k=0;k<3;k++)for(int j=0;j<12;j++){
        int age=(t+29*k)%84;
        if(age<50){
            float theta=j*.5236f;
            disk(s,44+65*k+int(age*.57f*std::cos(theta)),46+int(age*.47f*std::sin(theta))+age/6,age<32?2:1,k==0?gold:k==1?mint:rose);
        }
    }
    s.gradientV(0,95,240,70,sea[area],deep[area]);
    for(int k=0;k<65;k++)s.hline((k*43+t/4)%242-4,97+k*13%67,6,shine[area]);
    for(int row=0;row<3;row++){
        int b=76+row*35;
        for(int j=-15;j<=16;j++){
            int w=105+row*4-j*j/17;
            s.hline(120-w,b+j+7,2*w,brown);s.hline(120-w,b+j+4,2*w,gold);
            s.hline(120-w,b+j,2*w,area==2?hex(0x99556a):area?hex(0x52ad6f):hex(0x68d1b8));
        }
        if(done>=3){
            s.hline(30,b+6,180,white);
            for(int i=0;i<3;i++){
                int x=66+i*54;
                if(row)s.vline(x,b-28,34,gold);
                for(int d:{-1,1})disk(s,x+d*4,b+3,2,leaf);
                if(festival){
                    s.vline(x,b-20,26,brown);
                    for(int k=0;k<3;k++)disk(s,x,b-19+k*6,2,k%2?rose:gold);
                }
            }
        }
        for(int col=0;col<4;col++){
            int i=4*row+col,x=39+54*col,r=save.stage(area,i);
            if(i==focus)s.roundRect(x-23,b-32,47,39,deep[area],gold);
            landmark(s,x,b,area,i,r,t);
            if(i==focus){
                for(int d:{-1,1})mid(s,b-18,d>0?"←":"→",gold,1,x+d*19);
            }
            if(focus>=0 && r<3 && save.missing(area,i).empty() && save.cost(area,i)<=save.stars)
                star(s,x-16,b-26,4+t/10%2,gold);
            if(focus>=0)for(int z=0;z<3;z++)s.fillRect(x-8+z*6,b+3,5,2,z<r?gold:navy);
        }
    }
    if(focus<0){
        int n=save.local(area);
        for(int j=0;j<std::min(3,n);j++)
            pet(s,64+54*j,83+35*j,save.resident(area,(t/180+j)%n),1,t+13*j);
    }
}
void rebuild(Screen& s,const Game& g){
    int a=g.area,j=g.choice,r=g.rank(j);
    auto& v=g.save;
    townMap(s,a,g.t,v,j);
    s.fillRect(0,0,240,24,navy);
    mid(s,7,islands[a],white,1,59);
    mid(s,7,to_string(v.restored(a))+"/36",mint,1,139);
    mid(s,7,"★ "+to_string(v.stars),gold,1,202);
    s.roundRect(7,24,226,17,navy,deep[a]);
    mid(s,29,g.notice?g.note:v.restored(a)==works?"かんせい！ たま +1":"しまを なおす   "+to_string(v.totalBuilt())+"/108",gold);
    s.fillRect(0,163,240,125,navy);
    s.hline(0,163,240,shine[a]);
    mid(s,172,projects[a][j],white,2);
    mid(s,195,r==3?"Lv.3   MAX":"Lv."+to_string(r)+" → "+to_string(r+1)+"    ★ "+to_string(v.cost(a,j)),gold);
    mid(s,213,effect(j,std::min(3,r+1)),mint);
    auto msg=v.missing(a,j);
    if(r==3)msg="ふっこう かんりょう！";
    else if(msg.empty())msg=v.cost(a,j)>v.stars?"あと ★ "+to_string(v.cost(a,j)-v.stars):"A で "+string(r?"レベルアップ":"なおす");
    strip(s,237,msg,gold);
    mid(s,258,"↑↓←→ えらぶ   L R なおせる ばしょ",white);
    mid(s,274,"A けってい    B もどる",sky);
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
void apparition(Screen& s,const Game& g){
    int f=g.sceneFrame,k=numberOf(g.target)%36-34+2*g.area;
    int age=f-Game::revealAt;
    const char* omen[]={"うみの おとが きえた…","つきが しおを ひく…",
        "もりが めを さます…","よるが あけていく…","はいから ひが ともる…","だいちが うごきだす…"};
    Color aura[]={sky,hex(0xae92ff),mint,hex(0xffae66),rose,hex(0xff802e)};
    Color light=aura[k];
    int power=std::clamp(age+5,0,16);
    s.gradientV(0,0,240,206,navy,mix(navy,light,5+power/2));
    s.gradientV(0,206,240,82,mix(navy,light,5+power/2),navy);
    for(int i=0;i<72;i++){
        int x=(i*103+19)%240,y=208-(i*57+f*(1+i%3)/2)%206;
        if(k==0 || k==1){
            disk(s,x,y,2+i%3,light);disk(s,x,y,1+i%3,deep[0]);
        }else if(k==2 || k==3){
            x+=int(9*std::sin(i+f*.06f));
            bar(s,{{float(x-2),float(y)},{float(x+1),float(y-2)}},1,i%2?light:gold);
        }else s.fillRect(x,y,2,2+i%6,i%2?gold:light);
    }
    int r=std::min(74,30+f);
    disk(s,120,122,r+4,mix(navy,light,7));
    disk(s,120,122,r+1,gold);
    disk(s,120,122,r,mix(light,white,4+power/2));
    if(k==1)disk(s,143,106,r-5,mix(navy,light,6));
    for(int i=0;i<24;i++){
        float a=i*.2617994f+f*.009f,u=std::cos(a),v=std::sin(a);
        int len=r+7+(i%2?0:std::max(0,34-std::abs(age-5)));
        bar(s,{{120+u*r,122+v*r},{120+u*len,122+v*len}},1,i%2?light:gold);
        if(i%3==0)star(s,120+u*len,122+v*len,3+f/6%3,white);
    }
    int y=123+std::max(0,42-f)+int(3*std::sin(f*.08f));
    wildlife(s,120,y,g.target,5,f,std::clamp(age*2,0,29));
    if(age>=0 && age<15){
        int w=110-std::abs(age-7)*6;
        s.hline(120-w,y-70+age*10,2*w,white);
        for(int d:{-1,1})star(s,120+d*w,y-70+age*10,6,gold);
    }
    if(age<0)s.blendRect(0,0,240,288,navy,std::max(0,16-f/2));
    if(age<14)mid(s,221,omen[k],white);
    else{
        for(int d:{-1,1}){
            s.hline(d<0?18:170,21,52,gold);
            star(s,120+d*49,21,6,white);
        }
        mid(s,13,"でんせつ",gold,2);
        int w=std::min(116,(age-13)*12);
        s.fillRect(120-w,204,2*w,33,navy);
        for(int h:{204,236})s.hline(120-w,h,2*w,gold);
        if(age>=23){
            mid(s,212,species(g.target).name,white,2);
            mid(s,247,species(g.target).note,gold);
        }
    }
    if(f>=18)mid(s,273,"A はやおくり",sky);
}
void mystery(Screen& s,int x,int y,const Game& g){
    for(int i=0;i<8;i++){
        float a=g.t*.04f+i*.785398f;
        star(s,x+30*std::cos(a),y+27*std::sin(a),4,i%2?gold:white);
    }
    wildlife(s,x,y,g.revealed,2,g.t,0);
    star(s,x,y,6+g.t/9%3,gold);
    star(s,x,y,4,white);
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
        else if(g.omen())mystery(s,120,121,g);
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
            else if(g.omen())mystery(s,p.x,p.y,g);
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
    if(g.guard && g.page==Live)s.fillRect(99,263,42*g.guard/(g.protection()),2,gold);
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
    if(g.omen()){
        for(int y:{22,263}){
            s.hline(0,y,240,gold);
            for(int j=0;j<6;j++)star(s,(j*40+t/2)%240,y,3,white);
        }
    }
    if(g.page==Ready)strip(s,272,g.notice?g.note:tab.harbor && !g.charge?"Aで はっしゃ！ ひかる まとへ":g.charge==48?"はなすと うえの だいへ！":"A ためて はなす   MAXで うえへ  B しま",gold);
    else if(tab.waiting)strip(s,272,area==1?"ひかる はなへ！ B ひだり  A みぎ":"きいろで A か B！ いわを こわせ",gold);
    else if(tab.travel)strip(s,272,area==1?"つたに のって はなの もとへ！":"トロッコ はっしゃ！",mint);
    else if(g.omen() && !tab.mouth && !tab.bridge && !tab.fork && !tab.ride)
        strip(s,272,"★ でんせつの けはい！ まとへ ★",gold);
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
    else if(g.omen() && !tab.mouth && !tab.bridge && !tab.fork && !tab.ride)
        strip(s,272,"★ でんせつの けはい！ まとへ ★",gold);
    else if(tab.harbor && offset<65)strip(s,272,g.bossNext()?"みなとに ボス！ まんなかを ねらえ":"みなとが ひらいた！ まんなかを ねらえ",gold);
    else if(tab.prize && tab.prize>65)strip(s,272,"+3000  ★ +"+to_string(8+2*g.rank(7))+"  レアの チャンス！",gold);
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
constexpr const char* games[]={"ひかりを とめて","なかまキャッチ","かくれんぼ","あらしの ばんにん","まねっこダンス","ほしのリズム","いわを よけろ",
    "おおなみしずめ","つきの みち","せかいじゅの み","よあけの つばさ","ふっかつの ほのお","くにうみ"};
constexpr const char* tips[]={"きいろの なかで A","←→ で かごを うごかそう","でた ばしょを ← A → で おす","←→ で ねらって A で はっしゃ","おぼえた とおりに ← A →","わくに かさなったら A","←→ で いわの ない みちへ",
    "Aで なみを とびこえよう","←→で つきを ★に かさねよう","←→で えらび Aで すべて ともせ",
    "Aで はばたいて すきまを とおれ","Aおすと あがる みどりを キープ","↓の まんなかを ねらって Aで つむ"};
void drawBoss(Screen& s,int x,int y,int area){
    disk(s,x,y,41,navy);disk(s,x,y,37,area==0?violet:area==1?leaf:rose);
    for(int k:{-1,1}){
        disk(s,x+k*30,y-29,12,area==0?rose:gold);disk(s,x+k*14,y-1,9,white);
        disk(s,x+k*14,y,5,navy);bar(s,{{float(x+k*24),float(y-18)},{float(x+k*5),float(y-10)}},3,navy);
    }
    s.fillRect(x-7,y+17,15,4,navy);
}
void legendTrial(const Game& g,Screen& s){
    int f=g.elapsed,p=g.player;
    if(g.kind==7){
        pet(s,166,91,g.target,2,f);
        for(int x=0;x<240;x++){
            int h=187+int(4*std::sin((x+f)*.12f));
            s.vline(x,h,226-h,sea[0]);s.vline(x,h,3,white);
        }
        int x=g.waveX(),h=30+12*(f/86%2);
        for(int j=h;j>0;j--){
            int w=4+(h-j)/2;
            s.hline(x-w,188-j,2*w,j>h-6?white:sky);
        }
        disk(s,x-4,188-h,8,white);disk(s,x-7,192-h,5,sky);
        ball(s,61,178-g.leap());
        if(g.delay)star(s,61,165,8,rose);
    }else if(g.kind==8){
        disk(s,120,136,79,sky);disk(s,120,136,77,navy);
        pet(s,120,136,g.target,2,f);
        if(std::abs(p-g.moon())>23)mid(s,96,p<g.moon()?"→":"←",gold,1);
        auto orbit=[](int angle){return V{120+73*std::sin(angle*.0174533f),136-73*std::cos(angle*.0174533f)};};
        for(int d=-23;d<=23;d++){
            auto v=orbit(g.moon()+d);disk(s,v.x,v.y,6,brown);
        }
        auto m=orbit(g.moon()),v=orbit(p);
        star(s,m.x,m.y,12,gold);
        disk(s,v.x,v.y,10,white);disk(s,v.x+4,v.y-3,8,navy);
        s.fillRect(86,175,68,6,deep[0]);s.fillRect(86,175,g.focus*68/55,6,gold);
    }else if(g.kind==9){
        s.fillRect(110,92,21,131,brown);
        for(int j=0;j<5;j++){
            int x=32+j*44;
            bar(s,{{120,209},{float(x),150}},3,brown);
            disk(s,x,136,26,leaf);
        }
        pet(s,120,84,g.target,2,f);
        for(int j=0;j<5;j++){
            int x=32+j*44;
            if(std::abs(j-p)<=1)disk(s,x,143,20,mint);
            disk(s,x,143,18,navy);
            if(g.buds&(1<<j))star(s,x,143,14,gold);
            else disk(s,x,143,7,deep[0]);
            if(j==p)mid(s,168,"↑",white,2,x);
        }
        strip(s,215,g.delay?"はなが さいた！":"えらんだ みと りょうどなりが はんてん",mint);
    }else if(g.kind==10){
        s.gradientV(0,52,240,174,deep[0],hex(0xfca15d));
        disk(s,177,95,32,gold);disk(s,177,95,28,white);
        int x=60+2*(80-f%96),y=g.skyGate();
        for(int d:{-1,1}){
            int top=d<0?52:y+27;
            s.fillRect(x-5,top,11,d<0?y-26-top:226-top,navy);
            disk(s,x,y+27*d,7,gold);
        }
        s.vline(x,y-24,49,mint);
        pet(s,60,p/10,g.target,1,f);
        if(g.delay)star(s,60,p/10,9,rose);
    }else if(g.kind==11){
        for(int j=0;j<20+g.progress*7;j++){
            int x=120+(j*43%101)-50,y=166-(j*31+f*2)%(32+g.progress*13);
            star(s,x,y,3+j%5,j%2?rose:gold);
        }
        pet(s,120,134-8*g.progress,g.target,2,f);
        s.roundRect(27,185,186,29,navy,white);
        s.fillRect(34+g.heat()-18,188,37,23,leaf);
        star(s,34+p,199,10,std::abs(p-g.heat())<=18?gold:rose);
        s.fillRect(34,219,172*g.focus/60,4,gold);
    }else{
        pet(s,120,76,g.target,2,f);
        s.fillRect(0,216,240,11,sky);
        for(int i=0;i<=g.progress+1;i++){
            bool moving=i>g.progress;
            int x=moving?g.stone():g.slabs[i],y=203-i*15;
            if(moving)s.fillRect(g.slabs[i-1]-32,y,65,15,leaf);
            s.roundRect(x-32,y,65,15,moving?gold:brown,navy);
            s.hline(x-29,y+2,59,moving?white:mint);
            for(int j=-2;j<=2;j++)s.hline(x+j*10,y+8,4,navy);
        }
        mid(s,105,"↓",gold,1,g.slabs[g.progress]);
    }
}
void trialDraw(Game& g,Screen& s){
    mid(s,14,games[g.kind],gold,2);
    s.roundRect(19,38,202,8,navy,white);s.fillRect(21,40,198*g.timer/g.limit,4,mint);
    int t=g.t;
    if(g.kind>=7)legendTrial(g,s);
    else if(!g.kind){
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
    if(page==Legend)return apparition(s,*this);
    if(page==Story)return opening.draw(s);
    water(s,area,t);
    string stock="★ "+to_string(save.stars);
    if(page==Home){
        landscape(s,area,t,save);
        s.roundRect(24,5,192,30,navy,gold);mid(s,12,title,gold,2);mid(s,37,save.visit[area].lucky?"★ レアの チャンス！":"ふしぎな しまの だいぼうけん",white);
        strip(s,164,string("←  ")+islands[area]+(save.cleared&(1<<area)?" ★":"")+"  →",mint);
        string entries[]={"ピンボール","しまを なおす  "+to_string(save.restored(area))+"/36","なかま ずかん","あそびかた"};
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
        rebuild(s,*this);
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
        mid(s,26,intro?games[kind]:kind>=7 && won?"しれん たっせい！":welcome?"ただいま！":won?"やったね！":"おしい！",gold,2);
        disk(s,120,117,59,deep[area]);disk(s,120,117,55,sea[area]);
        if(!boss){
            portrait(s,120,116,target,t);
            s.roundRect(54,45,132,16,navy,badge[rarity(target)]);
            mid(s,49,string(ranks[rarity(target)])+"  "+numberLabel(numberOf(target)+1),badge[rarity(target)]);
        }
        else drawBoss(s,120,117,area);
        mid(s,188,boss?"あらしの ばんにん":species(target).name,white,2);
        if(intro){
            mid(s,218,tips[kind]);mid(s,236,kind==9?"となりも はんてん！ 3かい そろえよう":kind==8||kind==11?"ゲージを 6かい ためよう":firstRescue?"3かい とめて ぼくを みつけて！":boss?"5かい あてよう":to_string(required())+"かい せいこうで なかまに！",mint);
        }else{
            mid(s,216,!won?"また チャレンジしよう":boss?unlocked?(area==2?"ぜんぶの しまを すくった！":"つぎの しまが ひらいた！"):"ボスに かった！":
                newFriend?"なかまに なった！":"なかよし Lv."+to_string(save.level[target]),mint);
            mid(s,235,welcome && !(save.site(0)&1)?"★ +"+to_string(victoryFruit())+"  しまを なおす → とうだい":
                won?"★ +"+to_string(victoryFruit())+(boss && unlocked?"   でんせつ かいきん！":""):"★ +1",gold);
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
