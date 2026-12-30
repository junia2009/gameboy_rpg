#pragma once
namespace uri::pin {
constexpr int perIsland=36, speciesCount=108;
// Keep the nine founding partners at their original save indices.
constexpr int idAt(int pos){
    int a=pos/perIsland,k=pos%perIsland;
    return k<3?a*3+k:9+a*33+k-3;
}
constexpr int numberOf(int id){
    return id<9?id/3*perIsland+id%3:(id-9)/33*perIsland+3+(id-9)%33;
}
constexpr int rarity(int id){
    int k=numberOf(id)%perIsland;
    return k<18?0:k<28?1:k<34?2:3;
}
constexpr const char* ranks[]={"ノーマル","レア","スーパーレア","でんせつ"};
enum class Body { ancient, bat, bear, bee, beetle, bird, blob, boar, bug, cat, clam, crab, deer, divine, dragon, duck, fish, fox, frog, glider, golem, gull, hare, hedgehog, imp, jelly, leviathan, lizard, mole, monkey, moth, mouse, octo, otter, owl, panda, phoenix, puffer, raccoon, ray, scorpion, seal, shark, sheep, shrimp, snail, snake, spirit, squid, squirrel, star, stump, tiger, titan, turtle, whale, wolf };
enum class Mark { acorn, antler, bell, berry, bolt, bubble, bud, cap, coral, crest, crown, curl, feeler, fin, flame, flower, fluff, gem, glow, horn, kelp, lamp, leaf, lure, moon, none, rock, sailor, shell, smoke, spark, spike, sprout, sun, tool };
struct Species {
    const char* name;
    Body body;
    Mark mark;
    int color;
    const char* note;
};
inline constexpr Species guide[]={
    // しおかぜビーチ
    {"プククラゲ",Body::jelly,Mark::bubble,0,"とうだいのひかりでねむる。"},
    {"シオガニ",Body::crab,Mark::none,1,"ひろったボタンをならべる。"},
    {"ナミウサ",Body::hare,Mark::none,2,"なみをみっつとびこえる。"},
    {"ハマコロ",Body::seal,Mark::none,3,"すなにまあるいあとをのこす。"},
    {"アワフグ",Body::puffer,Mark::bubble,4,"おどろくとあわをはきだす。"},
    {"チビタコ",Body::octo,Mark::curl,1,"はちほんのてであくしゅする。"},
    {"スナヤドリ",Body::snail,Mark::shell,5,"ちいさなかいがらをひっこす。"},
    {"モズクマ",Body::bear,Mark::kelp,6,"しおかぜであたまをかわかす。"},
    {"ウキペン",Body::bird,Mark::sailor,7,"うきわにのってひるねする。"},
    {"マメマンタ",Body::ray,Mark::none,8,"すなのうえをかげがすべる。"},
    {"シマビレ",Body::fish,Mark::fin,9,"しまもようはきょうだいのしるし。"},
    {"カイコロン",Body::clam,Mark::none,10,"しずかになるとかおをだす。"},
    {"ミオラッコ",Body::otter,Mark::shell,5,"おなかにたからのいしをのせる。"},
    {"ソラカモメ",Body::gull,Mark::none,2,"ふねをおいこすのがすき。"},
    {"ウニマル",Body::puffer,Mark::spike,11,"よるだけトゲがやわらかい。"},
    {"コツブガメ",Body::turtle,Mark::sprout,6,"こうらにこけのにわがある。"},
    {"シオヒトデ",Body::star,Mark::none,12,"ひるまもほしをさがしている。"},
    {"ナギイルカ",Body::whale,Mark::fin,0,"なみのさきでくるりとまわる。"},
    {"サンゴジカ",Body::deer,Mark::coral,13,"つのにちいさなさかながすむ。"},
    {"ランプアンコウ",Body::fish,Mark::lure,11,"よるのみちをてらしてくれる。"},
    {"ヒスイエビ",Body::shrimp,Mark::crest,14,"うしろむきにすいすいおよぐ。"},
    {"チョウナミ",Body::moth,Mark::fin,8,"はねにしおのもようがうかぶ。"},
    {"カゼノコトリ",Body::gull,Mark::curl,0,"ふねのほにかぜをおくる。"},
    {"ツキイカ",Body::squid,Mark::moon,10,"みかづきのよるにまいおどる。"},
    {"アサヒアザラシ",Body::seal,Mark::sun,9,"ひのでをいちばんにみつける。"},
    {"ホシノスナ",Body::star,Mark::gem,4,"きらめくすなをふりまく。"},
    {"オトヒメダコ",Body::octo,Mark::flower,13,"うたうとサンゴがめをさます。"},
    {"オオウズマキ",Body::snail,Mark::curl,7,"からのなかにうずしおをかくす。"},
    {"ユメクジラ",Body::whale,Mark::moon,8,"ねむるしまのゆめをはこぶ。"},
    {"シンジュヒメ",Body::clam,Mark::crown,13,"ひとつぶのなみだからうまれた。"},
    {"ハクギンザメ",Body::shark,Mark::fin,3,"ぎんのせびれでなみをきる。"},
    {"ハヤテカジキ",Body::fish,Mark::horn,7,"あらしのまんなかをつらぬく。"},
    {"オーロラエイ",Body::ray,Mark::gem,14,"ひれのしたににじがかかる。"},
    {"リュウグウノコ",Body::dragon,Mark::coral,0,"うみのそこにみやこをつくる。"},
    {"ワダツミオウ",Body::leviathan,Mark::crown,7,"ひとうなりでうみをしずめる。"},
    {"ツキシオノミコ",Body::divine,Mark::moon,10,"つきをひいてみちしおをよぶ。"},
    // こもれびのもり
    {"ハネモチ",Body::moth,Mark::none,14,"つきたてみたいにやわらかい。"},
    {"モリネコ",Body::cat,Mark::none,4,"こもれびをつかまえてあそぶ。"},
    {"ワタフクロウ",Body::owl,Mark::none,10,"はおとをたてずにとびたつ。"},
    {"ドングリス",Body::squirrel,Mark::acorn,5,"しっぽにきのみをかくす。"},
    {"コケモグラ",Body::mole,Mark::sprout,6,"みずたまりのしたにすんでいる。"},
    {"シイタヌキ",Body::raccoon,Mark::cap,5,"きのこになりきってかくれる。"},
    {"ハッパガエル",Body::frog,Mark::leaf,15,"あまつぶをたいこにする。"},
    {"ミツバチコ",Body::bee,Mark::feeler,4,"はなのちずをおぼえている。"},
    {"ノイチゴモチ",Body::blob,Mark::berry,1,"いちごのにおいでみつかる。"},
    {"ハルハリネズミ",Body::hedgehog,Mark::flower,5,"はりにはなびらをかざる。"},
    {"マメシカ",Body::deer,Mark::bud,15,"くさのなかでかくれんぼ。"},
    {"キリカブン",Body::stump,Mark::sprout,5,"ねんりんをかぞえるとわらう。"},
    {"ポポヒヨ",Body::bird,Mark::fluff,4,"そよかぜにのってころがる。"},
    {"アメツムリ",Body::snail,Mark::leaf,6,"かさのしたであめをまつ。"},
    {"カサネミノ",Body::bug,Mark::acorn,9,"かれはをあつめてふくをぬう。"},
    {"ソヨウサ",Body::hare,Mark::leaf,2,"みみでかぜのむきをはかる。"},
    {"ツタザル",Body::monkey,Mark::curl,12,"つたのブランコがだいすき。"},
    {"ユウグレコウモリ",Body::bat,Mark::none,11,"ゆうひといっしょにおきる。"},
    {"スズランギツネ",Body::fox,Mark::bell,2,"あるくたびにすずのおと。"},
    {"コガネカブト",Body::beetle,Mark::horn,4,"ふといえだももちあげる。"},
    {"ヨツバパンダ",Body::panda,Mark::leaf,6,"よつばをみつけるめいじん。"},
    {"サクラモモンガ",Body::glider,Mark::flower,13,"はなふぶきとまいおりる。"},
    {"シズクチョウ",Body::moth,Mark::gem,0,"はねにあさつゆをためている。"},
    {"アケビヘビ",Body::snake,Mark::berry,10,"あまいにおいでみちあんない。"},
    {"コモレビクマ",Body::bear,Mark::sun,9,"あたたかいひざしをだきしめる。"},
    {"ホタルダマ",Body::bee,Mark::glow,7,"しっぽのひかりでへんじする。"},
    {"キノコトリオ",Body::stump,Mark::cap,1,"みっつのかさであめやどり。"},
    {"ミドリヤマネ",Body::squirrel,Mark::sprout,14,"きのねもとでふゆをこす。"},
    {"トキノフクロウ",Body::owl,Mark::moon,7,"よあけのじかんをしっている。"},
    {"シラカバオオカミ",Body::wolf,Mark::crest,3,"しろいこだちをかけぬける。"},
    {"ニジクワガタ",Body::beetle,Mark::antler,11,"あごのいろがなないろにかわる。"},
    {"ヤドリギノツノ",Body::deer,Mark::berry,6,"とりたちがつのにすをつくる。"},
    {"ハナカンムリ",Body::cat,Mark::flower,13,"しおれたはなをさかせる。"},
    {"ヒカリノコダマ",Body::spirit,Mark::glow,15,"きのこえをうつすちいさなせい。"},
    {"セカイジュウ",Body::ancient,Mark::antler,6,"せなかにさいしょのもりをのせる。"},
    {"ヨアケノシラトリ",Body::phoenix,Mark::sun,2,"はばたくとあさがやってくる。"},
    // ほしふるかざん
    {"ヒノピヨ",Body::bird,Mark::sprout,9,"たきびのそばでうたう。"},
    {"ホシツノ",Body::deer,Mark::horn,10,"つのでほしをかぞえる。"},
    {"マグモグラ",Body::mole,Mark::none,1,"じめんのぬくもりをたどる。"},
    {"スミコロ",Body::blob,Mark::smoke,16,"まっくろなあしあとをつける。"},
    {"イワダヌキ",Body::raccoon,Mark::rock,17,"いわのふりがすこしにがて。"},
    {"ホノオネズミ",Body::mouse,Mark::flame,9,"しっぽでこえだにひをつける。"},
    {"ユゲアヒル",Body::duck,Mark::smoke,2,"おんせんからなかなかでない。"},
    {"ガンセキガメ",Body::turtle,Mark::rock,17,"ころがるといわとまちがわれる。"},
    {"ヤキイモグラ",Body::mole,Mark::leaf,12,"やきいものばしょがわかる。"},
    {"チビトカゲ",Body::lizard,Mark::spike,6,"あついいしでおなかをあたためる。"},
    {"カナヅチドリ",Body::bird,Mark::tool,3,"くちばしでてつをたたく。"},
    {"ヒバナバチ",Body::bee,Mark::spark,1,"とぶたびにひばながちる。"},
    {"テツダンゴ",Body::bug,Mark::bolt,16,"まるまってレールをころがる。"},
    {"ボウシイワ",Body::stump,Mark::rock,5,"ぼうしのしたはひんやり。"},
    {"カマドン",Body::frog,Mark::flame,12,"おおきなくちでゆをわかす。"},
    {"マグマヘビ",Body::snake,Mark::flame,1,"ようがんのかわをさかのぼる。"},
    {"ケムリコウモリ",Body::bat,Mark::smoke,17,"けむりのなかでもまよわない。"},
    {"ホカホカヒツジ",Body::sheep,Mark::curl,2,"ふわふわのけがゆたんぽがわり。"},
    {"ルビーサソリ",Body::scorpion,Mark::gem,1,"しっぽのたまはあつくない。"},
    {"キンコウモリ",Body::bat,Mark::crown,4,"きんのこうみゃくをみつける。"},
    {"ギアグマ",Body::bear,Mark::bolt,16,"はぐるまをまわしてあそぶ。"},
    {"カザンオニ",Body::imp,Mark::horn,1,"くしゃみでけむりがふきだす。"},
    {"ユキドケギツネ",Body::fox,Mark::flame,3,"ゆきのしたのはるをさがす。"},
    {"ヒカリモグラ",Body::mole,Mark::lamp,4,"トンネルのさきでまっている。"},
    {"イワクダシシ",Body::boar,Mark::crest,12,"いわをくだいてみちをつくる。"},
    {"ヒバシリオオカミ",Body::wolf,Mark::flame,9,"はしったあとにひがともる。"},
    {"ガラスヤモリ",Body::lizard,Mark::gem,14,"とうめいなしっぽにそらがうつる。"},
    {"クロガネカブト",Body::beetle,Mark::bolt,7,"こうてつのつのでやまをけずる。"},
    {"ヨウガンザメ",Body::shark,Mark::flame,1,"ふんかこうにおおきなひれ。"},
    {"ホシクズゴーレム",Body::golem,Mark::gem,11,"ほしのかけらをあつめてあるく。"},
    {"アカツキノリュウ",Body::dragon,Mark::sun,9,"あさやけにまぎれてそらをとぶ。"},
    {"ライメイノトラ",Body::tiger,Mark::spark,4,"ほえるとかみなりがこだまする。"},
    {"オニビノメン",Body::spirit,Mark::flame,10,"まよったひとにひをともす。"},
    {"コクヨウノツノ",Body::imp,Mark::antler,16,"ガラスのつのにほしがやどる。"},
    {"ホムラノフシチョウ",Body::phoenix,Mark::flame,1,"はいのなかからなんどもはばたく。"},
    {"クニウミノカミ",Body::titan,Mark::crown,16,"ひとあしであたらしいしまをつくる。"},
};
static_assert(sizeof(guide)/sizeof(Species)==speciesCount);
inline const Species& species(int id){return guide[numberOf(id)];}
}
