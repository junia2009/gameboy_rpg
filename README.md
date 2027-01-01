# うりぼーい (URIBOY)

スマホのブラウザで遊べる、折りたたみ型携帯ゲーム機「うりぼーい SP」(パールブルー) と、そのための完全新作 RPG。
ゲーム本体は **C++** で書き、**WebAssembly** にしてブラウザで動かしています。

- 画面: 240×288 ドット (縦長) / 32768 色 (RGB555)
- 電源を入れると「うりぼーい」ロゴが降りてきて起動 → カセット選択メニュー
- カセット (ソフト) は `src/carts/<id>/` に 1 本ずつ。いまは:
  - **やおよろず ーちびがみと さとやまの ものがたりー** (`src/carts/rpg/`) … 里山・和風のモンスター育成 RPG。
    くわしくは [src/carts/rpg/README.md](src/carts/rpg/README.md)
  - **[GRAVITY SHIFT](src/carts/gravity/README.md)** (`src/carts/gravity/`) … L・R で重力を変えて連鎖を狙う落ち物パズル。
  - **[ABYSS](src/carts/abyss/README.md)** (`src/carts/abyss/`) … ライトを切り替えて深海生物と遺跡を観測する潜水艇アドベンチャー。
  - **[RALLY RUSH](src/carts/rally/README.md)** (`src/carts/rally/`) … ジャストミートやダイビングで打ち合う、5モードのテニス。
  - **[SKY BREAKER](src/carts/sky/README.md)** (`src/carts/sky/`) … 敵弾をかすめてブレイクを放つ、全3面の縦スクロールシューティング。
  - **[よふかしデパート](src/carts/depart/README.md)** (`src/carts/depart/`) … 時計が0時で止まった夜、閉店するデパートの売り場をめぐり、おばあちゃんが直した商品たちを迎えに行くローグライク。
  - **[うりぼうパーティ](src/carts/party/README.md)** … ひとりでCPUと対戦する全8種。川下りなど5つのサバイバルを収録。
  - **[うりぼうカジノ](src/carts/cards/README.md)** … 物語「6ばん さんばし」と全編を観られるシアター、共通コインで遊ぶトランプ3種。
  - **[HOVER DODGE 2](src/carts/ray/README.md)** … サブタイトル「STAR LEAF ほしめぐりの レイ」。HOVER DODGE の10年後。レイと パウロが 6つの星をめぐる横スクロールアクションRPG。クリア後は 4つの星の第2部へ。
  - **[うりぼうピンボール](src/carts/pinball/README.md)** … 3つの島で9匹の仲間を集め、施設を復興するピンボール。
  - **[DEEP OTHELLO](src/carts/othello/README.md)** (`src/carts/othello/`) … 深海の盤で CPU 4段階 (ひとつは かくし) や ふたりで対戦するオセロ。
- テーマカラー・サウンド・ライトは「せってい」で変更・保存 (ライトは本体のライトボタンでも切り替え)

## 遊びかた

| ボタン | スマホ | キーボード |
| --- | --- | --- |
| 電源 | OFF/ON スイッチ | P |
| 十字キー | ジョイスティック (触ったところが中心・4方向) | ← → ↑ ↓ / WASD |
| A / B | A / B | X / Z (K / J) |
| L / R | L / R | Q / E |
| START / SELECT | START / SELECT | Enter / Shift |
| ライト | LIGHT ボタン | L |

スマホではホーム画面に追加すると全画面のアプリのように遊べます (PWA)。

ホーム画面の カセットの となりにある **こうりゃくぼん** (赤い本) を えらぶと、「やおよろず」の
かんぜん こうりゃくぼん が ひらきます。ページは ◀ ▶ / スワイプ / ← → キーで めくれます (`guide/` で ちょくせつ ひらくことも できます)。

## 構成

```
src/core/            うりぼーい本体 (プラットフォーム非依存の C++20)
  console.*          電源・シーン遷移・フェード・設定
  screen.*           240x160 RGB555 の描画、8x8 フォント、ウィンドウ枠
  art.*              ドット絵素材 (ロゴ・ウリボー・アイコン)。ソース中に文字列で描いている
  audio.*            効果音シーケンサ (矩形波 / ノイズ、PSG 風) と MML で かく BGM プレイヤー
  theme.h            メニューのテーマカラー
  scenes/            起動ロゴ・カセット選択メニュー・せってい・読み込み
  cart_registry.*    カセットの とうろく (カセットが じぶんで とうろくする)
src/carts/<id>/      カセット 1 本ぶん (コード・素材・テスト。ほかの カセットとは わける)
src/platform/web/    Emscripten 用のエントリポイント
src/platform/native/ ヘッドレス実行 (スクリーンショットを撮る動作テスト。カセットごとの テストを よぶ)
web/                 パールブルーの SP 風外装 (HTML/CSS/JS)、PWA
web/guide/           やおよろず こうりゃくぼん (ページを めくる 本。index.html と img/ は じどうで つくる)
tools/guide/         こうりゃくぼんの 文章 (content.py) と ページを つくる スクリプト (build_guide.py)
tools/               本体の フォント・アイコンの 生成スクリプト
assets/fonts/        美咲フォント
```

新しいカセットの つくりかた と、いくつかの カセットを べつべつに (ほかの AI や ひとと 並行して) つくるときの
きまりは [CONTRIBUTING.md](CONTRIBUTING.md) に まとめています。

## ビルド

```sh
# Web 版 (Emscripten が必要) -> dist/
./build_web.sh
cd dist && python3 -m http.server 8000   # http://localhost:8000

# ネイティブの動作テスト (画面を PPM で保存。shots/core/ と shots/<カセットid>/ に できる)
cmake -S . -B build/native && cmake --build build/native
./build/native/uriboy_headless shots/          # ぜんぶ
./build/native/uriboy_headless shots/ rpg rpg2 rpg3 rpg4 rpg5 rpg6 rpg7 rpg8 rpg9 rpg10 rpg11 rpg12   # やおよろず だけ (12に わけて いっしょに はしらせても よい)

# こうりゃくぼんを つくりなおす (ゲームの データ・マップ・ドット絵を エンジンから かきだして ページに する)
python3 tools/guide/build_guide.py
```

## 公開

`main` ブランチに push すると GitHub Actions (`.github/workflows/pages.yml`) がビルドして GitHub Pages に公開します。

## クレジット

- フォント: [美咲フォント](https://littlelimit.net/misaki.htm) Copyright(C) 2002-2019 Num Kadoma (`assets/fonts/misaki.txt`)
