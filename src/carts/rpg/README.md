# やおよろず ーちびがみと さとやまの ものがたりー

うりぼーい の だい 1 だん カセット。里山・和風の モンスター育成 RPG。

- ねっこむらの 探索 → 2日目の ぎしきで さいしょの ちびがみを えらぶ → ライバル ミナモとの うでくらべ
- 北の「ささやきの こみち」の くさむらで 野生の ちびがみと ターン制バトル。おだんごを さしだして なかまに する
- こみちには うでくらべを もうしこんでくる ひとたち。かつと もらえる おかね (もん) で むらの だんごやで かいもの
- こみちの 3にんに かつと がけくずれが どかされ、『ちびがみの もり』へ (Lv8〜15 の あいて・ほこらで かいふく)
- もりの にしに『かわせの さと』。みずの やしろの しれん (かんぬしの ミズキ) に かつと『みずの しるし』
- ちびがみは レベルで しんかする (12タイプ・しんかの えんしゅつ)
- メニューの「ずかん」: 200ばんまでの みつけた・なかまにした きろく
- ばしょごとの オリジナル BGM

## ファイル

```
rpg_cart.cpp       カセット本体 (タイトル・ラベル絵・本体への とうろく)
gfx.*              人物・地形タイル・建物・やたい の ドット絵
world.*            マップ (ねっこむら・家の中・やしろ・こみち・もり・かわせの さと・みずの やしろ)、会話、野生の出現テーブル、みちの ひと
game.*             進行状況・なかま・どうぐ・おかね と セーブ (localStorage の yaoyorozu.save)
creatures.*        ちびがみの 種族・タイプ相性・わざ・能力値の 計算
chibigami_*.inc    ちびがみの ドット絵 しょうめん / うしろすがた (assets/chibigami*.txt から 生成)
evolve_scene.cpp   しんかの えんしゅつ (B で とめられる)
battle_scene.cpp   ターン制バトル (わざ・相性・急所・経験値とレベルアップ・どうぐ・おだんご・いれかえ・にげる)
ui.*               会話ウィンドウ・効果音
learn_prompt.*     わざを おぼえる やりとり (いっぱいなら わすれる わざを えらぶ)
music.*            BGM (MML。むら・こみち・もり・いえ・やしろ・タイトル・バトル・かった)
*_scene.cpp        タイトル / オープニング(なまえ入力) / フィールド(なかま画面・バッグ・だんごや・ねる・回復)
rpg_test.cpp       ヘッドレスの 動作テスト (ネイティブ だけ)
assets/            ちびがみの ドット絵原稿
tools/             gen_chibigami.py (原稿 → .inc)・shape_chibigami.py (かたちを くみあわせて かく 下書き → assets/chibigami_shapes.txt)・chibigami_plan.py (図鑑こうそう → docs/)
docs/              chibigami_zukan.md (200しゅの ちびがみ 図鑑こうそう)
```

ちびがみの 絵を かえたら:

```sh
python3 src/carts/rpg/tools/gen_chibigami.py --preview /tmp/chibi.png
```

ちびがみ 200しゅの こうそうは [docs/chibigami_zukan.md](docs/chibigami_zukan.md)。
なおすときは `tools/chibigami_plan.py` を なおして `python3 src/carts/rpg/tools/chibigami_plan.py`。
