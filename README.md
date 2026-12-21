# うりぼーい (URIBOY)

スマホのブラウザで遊べる、折りたたみ型携帯ゲーム機「うりぼーい SP」(パールブルー) と、そのための完全新作 RPG。
ゲーム本体は **C++** で書き、**WebAssembly** にしてブラウザで動かしています。

- 画面: 240×160 ドット / 32768 色 (RGB555。ゲームボーイアドバンスと同じ仕様)
- 電源を入れると「うりぼーい」ロゴが降りてきて起動 → カセット選択メニュー (DS 風)
- 第 1 弾カセット「やおよろず ーちびがみと さとやまの ものがたりー」
  (里山・和風のモンスター育成 RPG。ねっこむらの探索 → 2日目の ぎしきで さいしょの ちびがみを えらぶ →
  ライバル ミナモとの うでくらべ → 北の「ささやきの こみち」の くさむらで 野生の ちびがみと ターン制バトル →
  おだんごを さしだして なかまに する。こみちには うでくらべを もうしこんでくる ひとたち、
  かつと もらえる おかね (もん) で むらの だんごやで かいもの。ばしょごとの オリジナル BGM つき)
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

## 構成

```
src/core/            うりぼーい本体 (プラットフォーム非依存の C++20)
  console.*          電源・シーン遷移・フェード・設定
  screen.*           240x160 RGB555 の描画、8x8 フォント、ウィンドウ枠
  art.*              ドット絵素材 (ロゴ・ウリボー・アイコン)。ソース中に文字列で描いている
  audio.*            効果音シーケンサ (矩形波 / ノイズ、PSG 風) と MML で かく BGM プレイヤー
  theme.h            メニューのテーマカラー
  scenes/            起動ロゴ・カセット選択メニュー・せってい・読み込み
src/carts/rpg/       新作 RPG「やおよろず」のカセット
  gfx.*              人物・地形タイル・建物のドット絵
  world.*            マップ (ねっこむら・家の中・やしろ・こみち)、会話、野生の出現テーブル、みちの ひと
  game.*             進行状況・なかまとセーブ (localStorage の yaoyorozu.save)
  creatures.*        ちびがみの種族・タイプ相性・わざ・能力値の計算
  chibigami_*.inc    ちびがみのドット絵 しょうめん / うしろすがた (assets/chibigami.txt から生成)
  battle_scene.cpp   ターン制バトル (わざ・相性・急所・経験値とレベルアップ・どうぐ・おだんご・いれかえ・にげる)
  ui.*               会話ウィンドウ・効果音
  music.*            BGM (MML。むら・こみち・いえ・やしろ・タイトル・バトル・かった)
  *_scene.cpp        タイトル / オープニング(なまえ入力) / フィールド(なかま画面・バッグ・だんごや・ねる・回復)
src/platform/web/    Emscripten 用のエントリポイント
src/platform/native/ ヘッドレス実行 (スクリーンショットを撮る動作テスト)
web/                 パールブルーの SP 風外装 (HTML/CSS/JS)、PWA
tools/               フォント・アイコン・ちびがみ絵の生成スクリプト
assets/              ちびがみのドット絵原稿 (python3 tools/gen_chibigami.py で .inc に変換)
```

新しいゲームは `uri::Cartridge` を継承して作り、`Console::insertCartridge()` で差し込みます。

## ビルド

```sh
# Web 版 (Emscripten が必要) -> dist/
./build_web.sh
cd dist && python3 -m http.server 8000   # http://localhost:8000

# ネイティブの動作テスト (画面を PPM で保存)
cmake -S . -B build/native && cmake --build build/native
./build/native/uriboy_headless shots/
```

## 公開

`main` ブランチに push すると GitHub Actions (`.github/workflows/pages.yml`) がビルドして GitHub Pages に公開します。

## クレジット

- フォント: [美咲フォント](https://littlelimit.net/misaki.htm) Copyright(C) 2002-2019 Num Kadoma (`assets/fonts/misaki.txt`)
