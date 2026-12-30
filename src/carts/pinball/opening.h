#pragma once
#include "island.h"

namespace uri::pin {
constexpr auto storyKey="pinball.opening.v1";
struct Line {const char *who,*a,*b;int frames;};
constexpr Line story[]={
    {"？？？","「だれか…… きこえる？」","なみうちぎわで ちいさな こえがした。",270},
    {"うりぼう","「えっ？ この たまが しゃべった！」","ひかりの なかに だれか いる。",255},
    {"プククラゲ","「ぼく、プククラゲ。まいばん みんなで","とうだいの したで あそんでたんだ」",300},
    {"プククラゲ","「でも あらしで あかりが きえて……","みんな しまに かえれなく なっちゃった」",310},
    {"うりぼう","「じゃあ ぼくが むかえに いくよ！","いっしょに とうだいを なおそう」",255},
    {"プククラゲ","「たまを はじいて ★ を 5つ ともして。","ぼくも なかまに なって てつだうよ！」",315},
    {"うりぼう","「まっててね、プククラゲ！」","ほしの みを あつめて しまに あかりを。",240}
};
struct Opening {
    int line=0,frame=0;
    bool launch=false;
    static int ease(int t,int n,int dist){
        float u=std::clamp(float(t)/n,0.f,1.f);
        return int(dist*u*u*(3-2*u));
    }
    static int wave(int t,int r){return int(std::sin(t*.045f)*r);}
    static void shore(Screen& s,int t,int dawn){
        Color horizon=mix(hex(0x735598),hex(0xffae70),dawn);
        s.gradientV(0,0,240,118,navy,horizon);
        for(int i=1;i<48;i++){
            int x=i*73%240,y=16+i*i*17%85;
            if((i*23+t)%143<10)star(s,x,y,3,white);
            else s.pset(x,y,sky);
        }
        disk(s,185,75+dawn*2,21,gold);disk(s,185,74+dawn*2,19,white);
        for(int k=0;k<5;k++){
            int x=k*58-8;
            for(int j=0;j<30;j++)s.hline(x-j,100+k%3*4+j,2*j+1,deep[0]);
        }
        s.gradientV(0,114,240,90,sea[0],navy);
        for(int i=0;i<68;i++){
            int x=(i*53+t/4)%260-10,y=116+i*17%85;
            s.hline(x,y,4+i%11, std::abs(x-182)<8+(y-114)/4?gold:deep[0]);
        }
        for(int x=0;x<240;x++){
            int y=159+wave(t+x/2,3)+x/16;
            s.vline(x,y,5,white);s.vline(x,y+4,6,sky);
            s.vline(x,y+10,42,hex(0xd78460));
            s.vline(x,y+18,30,gold);
        }
    }
    static void beacon(Screen& s,int t,bool storm){
        bool dark=storm && t>=54;
        if(!dark){
            int h=wave(t,22);
            for(int x=0;x<240;x++){
                int w=std::abs(x-120);
                s.blendRect(x,72+(x-120)*h/120-w/9,1,3+w*2/9,gold,9);
            }
        }
        for(int j=0;j<45;j++){
            int w=48+j*2;
            s.hline(120-w,153+j,2*w,j<5?mint:leaf);
        }
        for(int y=85;y<=160;y++){
            int w=13+(y-85)/8;
            s.hline(120-w,y,2*w,navy);
            s.hline(122-w,y,2*w-4,(y/18)%2?rose:white);
            s.hline(113+w,y,5,brown);
        }
        s.roundRect(113,140,14,21,brown,navy);
        s.fillRect(98,81,45,6,navy);
        s.fillRect(104,63,33,18,navy);
        for(int i=0;i<3;i++)s.fillRect(106+i*10,65,9,14,dark?deep[0]:gold);
        for(int i=0;i<15;i++)s.hline(99+i,62-i,43-i*2,i<4?brown:rose);
        s.fillRect(119,41,3,9,navy);
        if(!dark)star(s,120,72,12+wave(t,3),white);
        for(int i=0;i<3;i++){
            int sign=i==0?-1:1;
            int x=(i==0?65:i==1?166:206)+sign*(dark?ease(t-54,120,119):0);
            pet(s,x,151+i*8+wave(t+i*22,3)-(dark?ease(t-54,110,78):0),i,2,t);
        }
        if(storm){
            s.blendRect(0,0,240,205,navy,dark?7:4);
            for(int j=0;j<86;j++){
                int x=(j*31+960-t*2)%252,y=(j*43+5*t)%211;
                bar(s,{{float(x),float(y)},{float(x-3),float(y+7)}},0,sky);
            }
            if(t>=49 && t<62){
                bar(s,{{154,0},{123,32}},2,white);bar(s,{{123,32},{139,32}},2,white);
                bar(s,{{139,32},{120,55}},2,white);
                s.blendRect(0,0,240,205,white,5);
            }
        }
    }
    void draw(Screen& s) const {
        int t=frame;
        shore(s,t,line>=4?16:0);
        if(line==2 || line==3)beacon(s,t,line==3);
        else if(line==5){
            s.blendRect(0,0,240,205,navy,9);
            pet(s,120,64+wave(t,5),0,3,t);
            int hit=std::min(5,t/34);
            for(int i=0;i<5;i++){
                disk(s,40+40*i,117,16,navy);
                star(s,40+40*i,117,12,i<hit?gold:deep[0]);
            }
            int x=hit==0?12+ease(t,34,28):hit*40+ease(t%34,34,40);
            int y=126+int(45*std::sin((t%34)*3.14159f/34));
            if(hit==5){x=200-ease(t-170,62,80);y=126-ease(t-170,62,34);}
            disk(s,x,y,8,sky);disk(s,x,y,6,white);
            if(hit==5)for(int i=0;i<8;i++)star(s,70+i*15,53+wave(t+i*39,36),4,gold);
        }else{
            int x=line==0?224-ease(t,150,64):160;
            int y=line==0?132+ease(t,150,46):178;
            int r=line==1||line==4?31:10;
            if(line==1)r=10+ease(t,50,21);
            if(line==6)r=31-ease(t,65,21);
            y-=r-10;
            s.blit(art::uribo(line==0 && t<163?t/9%2:0),line==0?-55+ease(t-32,130,107):52,141,{.scale=3});
            for(int i=3;i>0;i--)disk(s,x,y,r+i*3,mix(sea[0],mint,14-i*4));
            disk(s,x,y,r,navy);disk(s,x,y,r-2,deep[0]);
            if(r>23)pet(s,x,y+wave(t,3),0,3,t);
            else star(s,x,y,r-2,white);
            star(s,x+r-1,y-r+1,4+wave(t,2),white);
            if(line==0 || line==1)mid(s,108,"?",gold,2,97);
            if(line==6)mid(s,57,"ほしの あかり",white,2);
        }
        s.fillRect(0,204,240,84,navy);s.hline(0,204,240,gold);
        auto& p=story[line];
        s.text(12,214,p.who,mint);s.text(12,231,p.a,white);s.text(12,246,p.b,white);
        mid(s,269,line+1==int(std::size(story))?
            (launch?"← もどる   A はじめる   START スキップ":"← もどる   A しまへ   START スキップ"):
            "← もどる   A つぎ   START スキップ",sky);
        s.hline(0,285,240*(line*p.frames+t)/(int(std::size(story))*p.frames),gold);
    }
};
}
