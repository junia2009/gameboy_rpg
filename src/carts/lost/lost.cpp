#include "lost.h"
#include "../../core/cart_registry.h"
namespace uri::lost {
namespace {
constexpr Color ink=hex(0x181730),sea=hex(0x224961),jade=hex(0x188873),tea=hex(0x92d765),cream=hex(0xfff1cc),gold=hex(0xffbb45),red=hex(0xf46c56),ice=hex(0x77efdc),rocky=hex(0x794451);
constexpr Color coats[]={red,tea,ice,gold,hex(0x559eff),hex(0xed89af),jade,hex(0xd68342),cream,ice,hex(0xb85d47),hex(0x998aff),hex(0x7465db),tea,sea,gold};
void oval(Screen& s,int x,int y,int a,int b,Color c){
    for(int i=-b;i<=b;i++){int w=int(a*std::sqrt(1.f-float(i*i)/(b*b)));s.hline(x-w,y+i,w*2+1,c);}
}
void mid(Screen& s,int y,string str,Color c=cream,int z=1,int x=120){
    s.bigText(x-Screen::textWidth(str)*z/2,y,str,c,ink,z);
}
void spark(Screen& s,int x,int y,int r,Color c){
    for(int i=-r;i<=r;i++){int w=(r-std::abs(i))*(r-std::abs(i))/r;s.hline(x-w,y+i,2*w+1,c);}
}
// Draw skin and skeleton from the same joints. The lab cuts this sprite into six tiles.
Sprite beast(int i,int t,bool bones,bool rare,bool lunar=false,bool imprint=false){
    Sprite sp{60,40,std::vector<Color>(2400,kClear)};
    auto dot=[&](int x,int y,Color c){if(x>0&&x<59&&y>0&&y<39)sp.px[y*60+x]=c;};
    auto egg=[&](int x,int y,int a,int b,Color c){
        for(int v=-b;v<=b;v++)for(int u=-a;u<=a;u++)
            if(v*v*a*a+u*u*b*b<=a*a*b*b)dot(x+u,y+v,c);
    };
    auto rod=[&](int x,int y,int X,int Y,int r,Color c){
        int n=std::max({1,std::abs(X-x),std::abs(Y-y)});
        for(int j=0;j<=n;j++)egg(x+(X-x)*j/n,y+(Y-y)*j/n,r,r,c);
    };
    Color skin=bones?cream:coats[i],shade=mix(skin,ink,6),trim=bones?cream:rare?gold:mix(skin,cream,10);
    bool fly=i==4||i==12,swim=i==5||i==14,longNeck=i==1||i==5||i==11;
    int bob=bones?0:t/14%2,h=longNeck?9:(i==0||fly||i==6?14:19)+bob;
    int tail=9+(i*7%10)+bob*2;
    if(imprint){
        // Fossil impressions around the skeleton keep corner pieces identifiable.
        for(int j=0;j<6;j++){
            int x=j%3*20+5,y=j/3*20+5;
            if(j<3){x+=j==0?0:8;y=4;}
            else {x+=j==5?9:0;y=34;}
            for(int k=0;k<=4;k++){
                dot(x+k,y-k,rocky);dot(x+k+1,y-k,rocky);
                if(k%2){dot(x+k-1,y-k-1,gold);dot(x+k+1,y-k+1,gold);}
            }
        }
    }
    for(int j=0;j<8;j++)egg(5+j*3,tail+(22-tail)*j/8,bones?1:1+j/2,bones?1:1+j/2,skin);
    if(swim||i==7){rod(7,tail,3,tail-6,1,trim);rod(7,tail,3,tail+6,2,trim);}
    for(int k=0;k<4;k++){
        int x=20+k%2*14+k/2*4,step=(bob*2-1)*(k>1?2:-2);
        if((i==0||i==6)&&k%2){rod(x,21,x+5,26,1,shade);continue;}
        int y=fly||swim?30:35;
        rod(x,22,x+step,y-2,bones?1:2,k<2?shade:skin);
        egg(x+step+1,y-1,3,1,k<2?shade:skin);
    }
    if(i==8||i==10)egg(17,18,5,6,shade);
    if(i==14||i==7||i==10)egg(27,20,16,10,bones?ink:shade);
    if(!bones){
        egg(28,21,14,i==7?11:8,shade);egg(28,19,13,i==7?10:7,skin);
        egg(29,24,10,3,trim);
        for(int j=0;j<4;j++)egg(20+j*5,16+j%2*2,2,2,shade);
    }else{
        rod(14,18,40,16,1,cream);
        for(int j=0;j<5;j++){
            int x=18+4*j;rod(x,18,x+1,23,0,cream);rod(x+1,23,x+3,26,0,cream);
        }
    }
    if(fly){
        int y=4+bob*5;
        for(int j=0;j<6;j++)rod(29,19+j,10+j*2,y+j*3,bones?0:2,j%2?trim:skin);
    }
    if(i==1||i==6||i==11||i==14)for(int k=0;k<4;k++)
        rod(17+k*5,14,15+k*5,10-(i==11?5:k%2*3),1,trim);
    rod(36,20,44,h,bones?1:4,skin);
    if(i==2||i==9||i==13)egg(40,h-3,5,9,trim);
    egg(46,h,8,7,skin);egg(52,h+2,5,4,skin);
    if(i==7){
        for(int k=0;k<3;k++)egg(21+k*6,16,2,3,trim);
    }
    if(i==14){
        rod(38,16,46,14,3,skin);rod(29,23,20,30,2,trim);
        egg(51,h+4,6,3,trim);
    }
    if(i==3){egg(45,h-7,11,5,bones?cream:red);egg(42,h-9,3,2,cream);egg(50,h-7,2,2,cream);}
    if(i==2||i==9||i==13||i==15){
        rod(46,h-5,50,h-12,1,trim);rod(53,h,56,h-5,1,trim);
        if(i==13)rod(48,h-8,44,h-13,1,trim);
    }
    if(i==10){egg(41,h,5,6,shade);rod(55,h+1,54,h+11,2,skin);rod(54,h+11,57,h+9,1,skin);}
    if(i==8||i==10||i==15)rod(51,h+4,53,h+(i==8?12:9),1,cream);
    if(i==15){egg(42,h-7,3,4,red);egg(54,h+2,3,3,red);}
    if(i==0||i==6||bones)for(int j=0;j<3;j++)rod(49+j*3,h+5,49+j*3,h+6,0,cream);
    rod(49,h+4,55,h+4,0,ink);dot(54,h+1,ink);
    egg(46,h-1,bones?3:2,bones?3:2,ink);
    if(!bones)dot(46,h-2,cream);
    if(rare&&!bones)for(int k=0;k<3;k++){
        int x=21+k*6;
        rod(x,16,x+2,20,1,gold);dot(x+1,17,cream);
    }
    if(lunar&&!bones){
        for(auto& c:sp.px)if(c!=kClear&&c!=ink&&c!=cream&&c!=gold)c=mix(c,hex(0x7792ff),7);
        egg(39,10,3,3,ice);egg(40,9,2,2,ink);
    }
    auto px=sp.px;
    for(int j=61;j<2339;j++)if(px[j]!=kClear)for(int d:{-60,60,-1,1})if(px[j+d]==kClear)sp.px[j+d]=ink;
    return sp;
}
void landscape(Screen& s,int a,int t,int floor){
    constexpr Color skies[]={hex(0x3587ac),hex(0x346995),hex(0x5959a4),hex(0x291d50)};
    constexpr Color sun[]={gold,cream,ice,hex(0xff93ac)};
    Color light=sun[a];
    s.gradientV(0,0,240,floor,skies[a],light);
    oval(s,179,52,27,27,light);
    for(int j=0;j<28;j++){
        int x=(j*137+t/9)%300-30,y=11+j*29%72;
        if(a>=2)spark(s,x,y,1+j%3,cream);
        else if(j%4==0){oval(s,x,y,20,3,cream);oval(s,x+5,y-4,8,5,cream);}
    }
    for(int k=0;k<3;k++)for(int x=0;x<240;x++){
        int y=floor-48+16*k+int(14*std::sin(x*.052+k*4)+8*std::sin(x*.113+k));
        s.vline(x,y,floor-y,mix(a==3?ink:sea,light,8-k*4));
    }
    if(a<3)for(int side:{0,1})for(int k=0;k<2;k++){
        int x=side?231-17*k:8+16*k,h=floor-63+k*24;
        s.fillRect(x-3,h,7,floor-h,ink);
        for(int j=0;j<4;j++){
            int y=h+j*9;
            if(a==2){
                for(int u=0;u<14;u++)s.hline(x-u,y+u,2*u+1,u<6?cream:sea);
            }else{
                int dx=(j%2?1:-1)*(7+j*2);
                oval(s,x+dx,y,14,8,ink);oval(s,x+dx,y-3,13,6,jade);
                s.hline(x+dx-4,y-8,8,tea);
            }
        }
    }
    if(a==1)for(int j=0;j<12;j++){s.hline((j*53+t/4)%240,floor-24+j*2,17,ice);}
    if(a==3)for(int x:{14,41,196,222}){
        int y=floor-40-x%31;s.fillRect(x-6,y,13,floor-y,ink);s.fillRect(x-9,y,19,4,sea);spark(s,x,y+11,4,ice);
    }
    s.fillRect(0,floor,240,288-floor,a==2?sea:ink);
    s.fillRect(0,floor,240,6,a==2?cream:a==3?rocky:jade);
    for(int j=0;j<52;j++){
        int x=j*71%240;
        s.hline(x,floor+j%5,4,light);
        if(j%3==0)for(int z=0;z<6;z++)s.hline(x-z/2,floor-z,2,a==2?cream:tea);
    }
}
void bone(Screen& s,int x,int y){
    for(int d:{-1,1}){oval(s,x+d*5,y-d*3,3,3,cream);oval(s,x+d*7,y,2,2,cream);}
    for(int j=-5;j<=5;j++)s.vline(x+j,y-1-j/3,4,cream);
}
void tile(Screen& s,const Sprite& sp,int n,int x,int y,int z){
    for(int v=0;v<20;v++)for(int u=0;u<20;u++){
        Color c=sp.at(n%3*20+u,n/3*20+v);
        if(c!=kClear)s.fillRect(x+u*z,y+v*z,z,z,c);
    }
}
}
void Game::draw(Console& c,Screen& s){
    s.clear(ink);
    auto num=[](int i){return to_string(i);};
    auto money=num(coins)+" G";
    auto band=[&](int y,string text,Color color=cream){
        s.roundRect(6,y-6,228,21,ink,sea);mid(s,y,text,color);
    };
    auto hint=[&](string text){band(269,flash?msg:text,flash?gold:ice);};
    if(page==Story||page==Camp||page==Map){
        int a=page==Map?site:page==Camp&&count()?pet/4:0;
        landscape(s,a,t,141);
        int hero=page==Map?4*a:page==Story?0:level[pet]?pet:0;
        bool fossil=page==Map?count()<site*3:page==Story?line!=2:!count();
        s.blit(beast(hero,t,fossil,quality[hero]==100,moon[hero]),80,65,{.scale=2});
        s.blit(art::uribo(t/16%2),32,114,{.scale=2});
        if(page==Map){
            band(14,"ちそう "+num(site+1)+" / 4",ice);
            mid(s,167,string("← ")+sites[site]+" →",gold,2);
            mid(s,199,"はっけん  "+num(count(site*4,4))+" / 4");
            mid(s,226,count()<site*3?num(site*3)+"しゅるいで かいほう":"この ちそうを ほってみよう",ice);
            hint("A はっくつ    B もどる");return;
        }
        mid(s,11,"LOST WORLD",gold,2);mid(s,35,"うりぼう ロストワールド");
        if(page==Story){
            const char* lines[][2]={{"おじいちゃんの はくぶつかん。","さいごの おきゃくさんが かえった。"},
                {"だれも いない はずなのに…","コトン。ほねの おくで おとが した。"},
                {"「ぼくの なかまを さがして！」","ウリは ブラシを にぎりしめた。"}};
            mid(s,174,lines[line][0],gold);mid(s,201,lines[line][1]);
            hint("A つぎへ    START スキップ");return;
        }
        mid(s,155,"ずかん "+num(count())+"/16       "+money,ice);
        string items[]={active?"ちょうさの つづき":"はっくつに いく","はくぶつかん","ほごくで そだてる","どうぐや"};
        for(int j=0;j<4;j++){
            int y=174+j*21;
            s.roundRect(32,y,176,19,j==menu?jade:sea,j==menu?gold:sea);
            mid(s,y+5,items[j],j==menu?gold:cream);
            if(j==menu)art::drawArrow(s,44,y+6,0,gold);
        }
        hint("↑↓ えらぶ   A けってい   B おわる");return;
    }
    if(page==Dig){
        const char* tools[]={"ブラシ","ハンマー","ドリル"};
        mid(s,9,string(sites[id/4])+"   "+num(found())+"/6   "+num(intact())+"%",gold);
        for(int j=0;j<48;j++){
            int x=9+j%8*28,y=31+j/8*28,d=rock[j];
            Color clay=mix(rocky,gold,2*d);
            s.fillRect(x,y,26,26,d?clay:sea);
            if(d){
                s.hline(x,y,26,mix(clay,cream,7));s.fillRect(x,y+23,26,3,rocky);
                for(int k=0;k<6;k++)s.hline(x+3+(k*13+j*7)%18,y+4+(j*3+k*7)%16,3,rocky);
                if(hidden[j]&&d==1)spark(s,x+13,y+12,9,gold);
                else if(signal(j))s.text(x+9,y+6,"?",cream,ink);
                for(int k=0;k<d;k++)s.fillRect(x+3+k*4,y+20,3,2,cream);
            }else if(hidden[j])bone(s,x+13,y+13);
            if(j==cell||(tool==1&&near(cell,j)==1)||(tool==2&&cell/8==j/8)){
                s.rect(x-1,y-1,28,28,j==cell?ice:gold);
                if(j==cell)s.rect(x,y,26,26,ice);
            }
        }
        mid(s,207,string(tools[tool])+(tool==2?" x"+num(bursts):"")+"    B もちかえ",ice);
        mid(s,226,"？の ますか となりに ほね");
        mid(s,242,"★ は ブラシで そっと ほろう",gold);
        hint("A ほる    START キャンプ");return;
    }
    if(page==Fit){
        auto sp=beast(id,0,true,false,false,true);
        mid(s,10,"ほねの パズル",gold,2);
        s.blit(sp,90,37);
        for(int j=0;j<6;j++){
            int x=25+j%3*64,y=86+j/3*64;
            s.fillRect(x,y,62,62,piece[j]==j?jade:sea);
            tile(s,sp,piece[j],x+1,y+1,3);
            if(j==slot||j==pick)s.rect(x-1,y-1,64,64,j==pick?gold:ice);
            if(j==slot)s.rect(x,y,62,62,cream);
        }
        mid(s,222,"みほんと おなじに！ みどりは せいかい",ice);
        mid(s,241,pick<0?"Aで ひとつ えらぼう":"いれかえる ばしょで A",gold);
        hint("B とりけし   START キャンプ");return;
    }
    if(page==Ending){
        landscape(s,3,t,146);
        for(int i=0;i<4;i++)s.blit(beast(4*i+(t/160)%4,t,false,true),60*i,108);
        s.blit(art::uribo(t/14%2),101,73,{.scale=2});
        mid(s,25,"LOST WORLD",gold,2);
        mid(s,171,"16しゅるいの あしおとが ひびく。");
        mid(s,194,"おじいちゃん、きこえる？");
        mid(s,217,"はくぶつかんは きょうも まんいんだよ。",gold);
        hint("A キャンプへ");return;
    }
    if(page==Light){
        landscape(s,light?3:0,t,141);
        s.blit(beast(id,t,false,intact()==100,light),60,66,{.scale=2});
        band(14,"どちらの ひかりで おこす？",gold);
        mid(s,162,names[id],cream,2);
        mid(s,197,light?"← つきの ひかり →":"← たいようの ひかり →",light?ice:gold);
        mid(s,220,light?"Lv.+1   にゅうかんりょう +2 G":"Lv.+2   はやく そだつ");
        mid(s,239,"つぎの ふくげんで えらびなおせるよ");
        hint("←→ えらぶ    A めざめる");return;
    }
    if(page==Hatch){
        landscape(s,id/4,t,172);
        int n=std::min(age,70);
        for(int j=0;j<24;j++){
            float r=(j*17+t)%64+18,angle=j*2.4f+t*.017f;
            spark(s,120+r*std::cos(angle),108+r*.8f*std::sin(angle),2+j%5,j%2?gold:cream);
        }
        s.blit(beast(id,t,n<70,intact()==100,moon[id]),30,58,{.scale=3});
        s.blendRect(0,0,240,288,cream,std::max(0,16-std::abs(age-70)));
        if(age<70){mid(s,204,"とくん… とくん…",ice);return;}
        band(12,visits[id]==1?"いのちが めざめた！":"なかまが そだった！",gold);
        mid(s,191,names[id],cream,2);mid(s,222,"ほぞんど "+num(intact())+"%    "+msg,gold);
        mid(s,243,count()==16?"ぜんしゅ ふくげん！ おめでとう！":intact()==100?"きんいろの もよう！":facts[id],ice);
        hint(count()==16&&visits[id]==1?"A つぎへ":"A ほごくへ   B キャンプ");return;
    }
    if(page==Hall){
        mid(s,10,"はくぶつかん",gold,2);
        mid(s,34,num(count())+"/16   つぎの にゅうかんりょう +"+num(admission())+" G",ice);
        for(int j=0;j<16;j++){
            int x=4+j%4*58,y=49+j/4*43;
            s.roundRect(x,y,57,42,j==pet?jade:sea,j==pet?gold:ink);
            if(level[j])s.blit(beast(j,0,true,false),x-2,y);
            else mid(s,y+16,"?",cream,1,x+28);
        }
        mid(s,229,level[pet]?string(names[pet])+"  "+num(quality[pet])+"%":sites[pet/4],gold);
        if(level[pet])mid(s,246,facts[pet]);
        hint("A ほごく    B キャンプ");return;
    }
    if(page==Shop){
        landscape(s,3,t,134);s.blit(art::uribo(t/20%2),87,70,{.scale=4});
        mid(s,12,"どうぐや",gold,2);mid(s,158,money,ice);
        mid(s,188,"ドリル  "+num(3+upgrade)+"かい",cream,2);
        mid(s,230,upgrade<3?"つかえる かいすう +1   "+num(cost())+" G":"さいこうの ドリルだ！",gold);
        hint("A かう    B キャンプ");return;
    }
    bool run=page==Run;
    landscape(s,pet/4,t,165);
    if(!run){
        int seen=0;
        for(int j=1;j<16&&seen<2;j++){
            int other=(pet+j)%16;
            if(!level[other])continue;
            int dx=(t/3+seen*122)%320;
            s.blit(beast(other,t+31*j,false,quality[other]==100,moon[other]),seen?260-dx:dx-60,91+seen*12,{.flipX=bool(seen)});
            seen++;
        }
    }
    int z=run?1:level[pet]<3?1:level[pet]<6?2:3;
    int pos=(t/2)%(420-120*z);
    int x=run?24:15+std::min(pos,420-120*z-pos);
    s.blit(beast(pet,t,false,quality[pet]==100,moon[pet]),x,165-36*z-(run?height():0),{.flipX=!run&&pos>210-60*z,.scale=z});
    band(13,string(names[pet])+"   Lv."+num(level[pet])+(level[pet]==6?"  おとな":""));
    if(run){
        int h=hurdle();s.fillRect(h-7,140,15,25,rocky);oval(s,h,140,8,4,gold);
        mid(s,190,num(hits)+" / 3",gold,2);mid(s,225,"のこり "+num(5-age/88)+"ほん");
        hint("A きりかぶを とぶ   B やめる");
    }else{
        const char* foods[]={"きのみ","さかな","はっぱ"};
        mid(s,182,level[pet]==6?"おおきく なったよ！":string("ほしいもの  ")+foods[favorite()],ice);
        mid(s,206,string("↑ ")+foods[food]+" ↓   6 G      "+money,gold);
        mid(s,230,"←→ なかま   A たべさせる");
        hint("START さんぽ   B キャンプ");
    }
    (void)c;
}
namespace {
struct Cart final:Cartridge {
    std::string_view title() const override{return lost::title;}
    std::string_view description() const override{return "かせきを ほって\nいのちを そだてよう";}
    const Sprite& label() const override{
        static const auto sp=Sprite::fromArt({
            "333333333333333333","333333332222222333","333333322222222233","333333122222122223",
            "333331222222222223","333331222222111113","233331222222222333","223312222223333333",
            "222222222222233333","322222222233333333","333222222333333333","333223322333333333",
            "333222322233333333","111111111111111111"},Pal{ink,sea,gold,jade});return sp;
    }
    std::unique_ptr<Scene> boot() override{return std::make_unique<Game>();}
};
std::unique_ptr<Cartridge> make(){return std::make_unique<Cart>();}
URI_REGISTER_CARTRIDGE(110,"lost",make);
}
}
