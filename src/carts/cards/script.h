#pragma once
#include <array>

namespace uri::cards::film {
// A shot can span many lines. Motion runs continuously across subtitle changes.
enum Shot { Sea, Pier, Cabin, Keys, Ticket, Salon, Engine, Bridge, Memory, Passage, Concert, Dawn, End };
enum Cast { None, Uri, Mio, Pon, Rin, Gou, Hou, Kid };
constexpr const char* who[]={"","ウリ","ミオ","ポン","リン","ゴウ","ホウ","ちいさな ウリ"};
enum Cue { Quiet, Horn, Three, Two, Rustle, Chime, Steam, Steps, Silence };
struct Beat {
    Shot shot;
    Cast actor;
    const char* a;
    const char* b="";
    Cue cue=Quiet;
    int seconds=5;
};
constexpr Beat opening[]={
    {Sea,None,"","",Horn,6},
    {Sea,None,"あすの あさ。","カジノせんは さいごの たびに でる。"},
    {Sea,None,"その いきさきを きめるのは","こんやの カジノで かった ひとり。"},
    {Pier,None,"","",Steps,4},
    {Pier,Uri,"6ばん… まだ のこってた。",""},
    {Pier,Uri,"むかしは ここからでも、","ピアノの おとが きこえた。"},
    {Keys,None,"","",Three,3},
    {Keys,Mio,"ウリ。あたしが 3つ たたいたら？"},
    {Keys,Kid,"ぼくが 2つ！","",Two,3},
    {Memory,Mio,"そう。おきゃくさんが いなくても","これで ふたりの がくだんだ。"},
    {Memory,Kid,"じゃあ、おきゃくさんは だれ？"},
    {Memory,Mio,"…おさかな？","",Chime,4},
    {Pier,None,"8年まえの あの よるから、","ねえちゃんの 3つは きこえない。",Silence,6},
    {Pier,Uri,"こんや ぼくが かったら、","もういちど ここに ふねを つける。"},
    {Cabin,Pon,"おい、そこの！ その きっぷじゃ","もう のれないよ。",Rustle},
    {Ticket,Pon,"6ばん さんばし、22時。","8年も まえの かたみちけんだ。"},
    {Ticket,Pon,"しかも なまえが ちがう。","…ミオ？"},
    {Cabin,Pon,"この カジノが できる まえは、","しまじゅうを まわる れんらくせんでね。"},
    {Cabin,Uri,"ミオは ぼくの ねえちゃん。","そのひ のれなかったんだ。"},
    {Cabin,Pon,"おまえ、あのときの ベルがかりか。","おれは ここの もと きっぷきりだ。"},
    {Cabin,Pon,"ひとつ せきが あいてる。","おれの ぶんだ。ほしけりゃ かちな。",Rustle},
    {Cabin,Uri,"おじさん、てふだが みえてるよ。"},
    {Cabin,Pon,"みせてんだよ。","…って いったら、しんじるかい？",Chime}
};
constexpr Beat boarding[]={
    {Cabin,Pon,"まいった。おれの ハッタリ、","むすめにしか きかねえや。",Rustle},
    {Ticket,Pon,"ほら、せきは おまえのだ。","こっちの ふるいのも かえすぞ。"},
    {Ticket,Uri,"…あれ？ この きっぷ、","もう あなが あいてる。"},
    {Ticket,Pon,"ああ。おれが きった。","あのこは たしかに のってたんだ。",Silence,6},
    {Cabin,Uri,"そんなはず ない。ぼく、","さんばしに ひとりで…"},
    {Cabin,Pon,"そこから さきは リンに ききな。","あのこに くつを かしたのは あいつだ。"},
    {Passage,None,"","",Steam,5},
    {Passage,Uri,"あの よる、ねえちゃんは うみの","むこうの まちへ いくはずだった。"},
    {Memory,Mio,"あした、げきじょうの しけんだよ。","うかったら まいにち ひけるんだ。"},
    {Memory,Kid,"…まいにち？","じゃあ、いつ かえってくるの？"},
    {Memory,None,"","",Horn,4},
    {Salon,Rin,"ウリ！ あのこの てがみ、よんだ？"},
    {Salon,Rin,"あら。その かお。あんたも ミオに","あやまって ほしいの？"},
    {Salon,Uri,"ぼくが あやまるんだよ。","ねえちゃんは わるくない。"},
    {Salon,Rin,"あたしは あのこの もと あいかた。","8年も まってるの、あたしのほう。"},
    {Salon,Rin,"よあけまえの びんで たびに でる。","こんやが ミオと ひける さいごの よる。"},
    {Salon,Rin,"つぎは あたしと しょうぶよ。","あんたが にげないか、みせて。",Rustle}
};
constexpr Beat shoes[]={
    {Salon,Rin,"…やるじゃない。","その て、まだ ふるえてるけど。"},
    {Salon,Uri,"どうして ねえちゃんに くつを？"},
    {Memory,Rin,"ふたりで げきじょうを うけるのに","ミオったら、ながぐつで きたのよ。",Steps},
    {Memory,Rin,"だから あたしの あかいのを かした。","あのこ、うれしそうに まわってた。"},
    {Memory,Rin,"そこへ 3つ。","まどの そとから、ちいさな おと。",Three},
    {Pier,Kid,"…ねえちゃん。","",Silence,4},
    {Pier,Uri,"ぼくだ。きいてほしくて、","ふねの はらを たたいた。"},
    {Pier,Uri,"いつもは ぼくが 2つなのに。","ひとりで ここに のこるのが こわくて…"},
    {Memory,Rin,"ミオは はだしで とびだした。","くつだけ きちんと そろえて。",Steps},
    {Memory,Rin,"あたしは ひとりで しけんに いった。","ふたりで ひく きょくを もってね。"},
    {Salon,Uri,"ごめん。リンの ゆめまで、ぼく…"},
    {Salon,Rin,"それ、あのこにも いわれた。","そのあと てがみが こなくなった。"},
    {Salon,Rin,"あたしが ほしかったのは、","つづきの がくふよ。"},
    {Keys,None,"ひだりての おとだけが、","とちゅうで きれていた。",Two},
    {Engine,Gou,"おい、そこ！ かまの まえに","かみを もってくるな！",Steam},
    {Engine,Uri,"ゴウさん。あのひ どうして","ねえちゃんを まってくれなかったの？"},
    {Engine,Gou,"ベルが なった。おれは うごかした。","あのひも、こんやも そうだ。"},
    {Engine,Gou,"つぎの ふだが うえか、したか。","3かい よめたら にっしを みせよう。",Chime}
};
constexpr Beat bell[]={
    {Engine,Gou,"ほらよ。よごれた ところは","おれの ゆびの あとだ。",Rustle},
    {Ticket,None,"21時56分 ミオ いちど げせん。","21時57分 しゅっこうの ベル。"},
    {Engine,Uri,"3分 はやい。","ぼくが ひいたのは…"},
    {Pier,Kid,"ねえちゃんが もどるまえに、","この ふね、いっちゃえば いい。",Silence,6},
    {Pier,None,"","",Chime,4},
    {Sea,None,"","",Horn,7},
    {Engine,Uri,"…わかってた。","あれが なんの ベルか、わかってた。"},
    {Engine,Gou,"おれも だ。とけいを みた。","それでも こどもの ベルで うごいた。"},
    {Engine,Gou,"しけんに おくれちゃ いかんと","おもってな。ミオが のってると…"},
    {Engine,Gou,"へんな もんだ。いまも ゆめの なかで","この レバーを もどしてる。"},
    {Passage,Uri,"8年、ぼくが さみしがったから","のりそこねた、って いってきた。"},
    {Passage,Uri,"ほんとは、ぼくが おいていった。"},
    {Bridge,Hou,"…その はなし、だれに するつもりだ。", "",Steps},
    {Bridge,Uri,"ねえちゃんに。さいごの ふねを","6ばんに つけて、こんどこそ おくる。"},
    {Bridge,Hou,"6ばんは もう ふねを つけられん。","くいが くさって おる。"},
    {Bridge,Hou,"それでも かつ りゆうが あるか？"},
    {Bridge,Uri,"…じゃあ、そばを とおって。","ねえちゃんを よんで はなしたい。"},
    {Bridge,Hou,"よし。せんちょうの わしを こえたら","さいごの あいてに あわせよう。",Rustle}
};
constexpr Beat sister[]={
    {Bridge,Hou,"6ばんの おきで 5分だ。","それなら ふねを とめられる。",Horn},
    {Bridge,Hou,"ただし、きみが かてば、だ。"},
    {Passage,None,"とびらの むこうから、","きいたことの ない きょくが した。",Steps},
    {Keys,None,"","",Three,4},
    {Keys,Uri,"…その つづき、しってる。","",Two,4},
    {Salon,Mio,"まだ おぼえてたんだ。","ウリ、おおきく なったね。"},
    {Salon,Uri,"ねえちゃんが、チャンピオン…？"},
    {Salon,Mio,"6年 れんぞく。おかげで まい年、","しまの がっこうに いけたんだ。"},
    {Salon,Mio,"この ピアノ、あした そこの こに","あげるの。もう ふねが なくなるから。"},
    {Salon,Uri,"…げきじょうは？"},
    {Salon,Mio,"つぎの 年に うけたよ。おちた。","その つぎも。3かいめは うかった。"},
    {Salon,Mio,"でも おきゃくさんが しずかすぎて。","あたし、こどもが うたうほうが すき。"},
    {Salon,Uri,"そんなの、ひとことも…"},
    {Salon,Mio,"てがみ、みんな もどってきたよ。","あんた、ひっこしさき かかなかった。",Silence},
    {Ticket,Uri,"…ぼくが ベルを ひいた。","わざと。ねえちゃんを いかせたくなくて。"},
    {Ticket,Uri,"ごめん。きっぷを かえせば、","あのひから やりなおせると おもった。"},
    {Salon,Mio,"…そっか。","",Silence,5},
    {Salon,Mio,"いま ちょっと、すごく はらがたつ。","あんた、あたしの 8年を かってに"},
    {Salon,Mio,"かわいそうな 8年に してたんだね。"},
    {Salon,Uri,"…うん。","いまの ねえちゃんの はなし、きかせて。"},
    {Salon,Mio,"いいよ。まずは ほんきで かかって。","あたしには あしたの やくそくが ある。",Rustle},
    {Salon,Uri,"しまに よってから 6ばんは？"},
    {Salon,Mio,"しおが ひく。あさの すいろを","とおれるのは、どっちか いちどだけ。"},
    {Salon,Mio,"あんたが かったら、あんたが きめて。","あたしの ぶんまで きめないでね。"}
};
constexpr Beat finale[]={
    {Salon,Mio,"…まけた。くやしい。","もう いっかい、って いいたい。",Rustle},
    {Salon,Uri,"ぼくも。あしたは どこで あえる？"},
    {Bridge,Hou,"そろそろ きめてくれ。","6ばん おきか、がっこうの しまか。",Horn},
    {Ticket,Uri,"6ばんに いったら、ぼくは また","ねえちゃんを あのひに つれていく。"},
    {Ticket,Uri,"…しまへ おねがいします。","ぼくも、ききに いっていい？",Chime},
    {Bridge,Mio,"うん。でも そのまえに、","ひとり つれてきて。"},
    {Passage,None,"","",Steps,4},
    {Passage,Uri,"リン！ まだ いる？","ねえちゃんが、いっしょに ひきたいって。"},
    {Passage,Rin,"あたしの ふねは あと 10分で でる。","…ながい きょく？"},
    {Keys,Mio,"あのときの つづき。","まだ ひだりてが かけてない。"},
    {Keys,Rin,"8年も あったのに？","…じゃあ、そこは あたしが ひく。",Two},
    {Concert,None,"","",Quiet,8},
    {Concert,None,"ふたりの おとが かさなった とき、","ぼくは ひとつも たたかなかった。"},
    {Concert,None,"はじめて、ねえちゃんの","おきゃくさんに なった。",Quiet,6},
    {Concert,None,"","",Chime,5},
    {Dawn,None,"","",Horn,6},
    {Dawn,Uri,"リンは まにあった。くつを ぬいで、","さんばしを はしっていった。"},
    {Dawn,Mio,"あんたの その きっぷ。","うら、まだ かける？"},
    {Ticket,None,"ぼくは あたらしい じゅうしょを、","こんどは ちゃんと ばんちまで かいた。",Rustle},
    {Dawn,Mio,"…あたし、まだ おこってるからね。"},
    {Dawn,Uri,"うん。らいしゅうも きていい？"},
    {Dawn,None,"","",Three,4},
    {Dawn,None,"","",Two,4},
    {End,None,"","",Quiet,8}
};
struct Reel { const Beat* lines; int count; };
template<int N> constexpr Reel reel(const Beat (&v)[N]) {return {v,N};}
constexpr Reel reels[]={reel(opening),reel(boarding),reel(shoes),reel(bell),reel(sister),reel(finale)};
}
