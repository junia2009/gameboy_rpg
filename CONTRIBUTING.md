# カセットの つくりかた と 並行開発の きまり

うりぼーい の ソフト (カセット) は 1 本ずつ `src/carts/<id>/` に わかれています。
カセットの なかだけで 完結するように なっているので、べつの ひと や AI が
同時に べつの カセットを つくっても、マージで ぶつからないように できています。

## 1. あたらしい カセットを つくる

1. `id` を きめる (英小文字と数字。例: `puzzle`, `racing`)。フォルダ名・テスト名・セーブの キーに つかう
2. `src/carts/<id>/` を つくり、その なかに コードを おく
   - `.cpp` は **CMakeLists.txt に かかなくても** じどうで ビルドに はいる
     (あたらしい ファイルを ふやしたら `cmake -S . -B build/native` を もういちど)
   - 名前空間は `uri::<id>` にする (ほかの カセットと 名前が かさならないように)
3. `uri::Cartridge` を 継承した クラスを つくり、`.cpp` の なかで とうろくする:

   ```cpp
   #include "../../core/cart_registry.h"

   std::unique_ptr<uri::Cartridge> makeCartridge() { return std::make_unique<PuzzleCartridge>(); }
   URI_REGISTER_CARTRIDGE(20, "puzzle", makeCartridge);   // (メニューの じゅん, id, つくる関数)
   ```

   メニューには じゅんばん (ちいさい ほうが ひだり) → id の じゅんで ならぶ。
   いまの つかいみち: `rpg` = 10。あたらしい カセットは 20, 30, … と 10 きざみで (かぶっても こわれない)
4. テストを `src/carts/<id>/<id>_test.cpp` に かく (`_test.cpp` で おわる ファイルは ネイティブの テスト だけに はいる):

   ```cpp
   #include "../../platform/native/cart_test.h"

   namespace {
   void run(uri::test::Context& ctx) {
       if (!ctx.bootCart("パズル")) return;        // メニューから きどう (title() と おなじ もじ)
       ctx.play({{uri::kA, 2, 30, "01_start"}});    // ボタン・おす長さ・まつ長さ・スクリーンショット名
       if (/* おかしい */ false) ctx.fail("なにが おかしいか");
   }
   }  // namespace
   URI_CART_TEST("puzzle", run);
   ```

   `./build/native/uriboy_headless shots puzzle` で その カセット だけ うごかせる。
   スクリーンショットは `shots/puzzle/` に できる。CI (GitHub Actions) は ぜんぶの テストを うごかす
5. カセットの せつめいは `src/carts/<id>/README.md` に かく。
   ルートの `README.md` には カセット一覧に 1 ぎょう たす だけに する

## 2. さわって いい ところ / いけない ところ

| ばしょ | 並行開発中 |
| --- | --- |
| `src/carts/<じぶんの id>/` | じゆうに |
| `README.md` の カセット一覧 | 1 ぎょう たす だけ |
| `src/core/` (本体)、`src/platform/`、`web/`、`CMakeLists.txt`、`build_web.sh`、`.github/` | **さわらない**。ひつようなら べつの 作業として そうだんする |
| `src/carts/<ほかの id>/` | **さわらない** |

本体の きのう (たとえば 音や 描画) が たりない ときは、まず カセットの なかで くふうする。
どうしても 本体を かえる ときは、その 変更 だけを さきに main に いれてから、カセットの 作業を つづける。

## 3. セーブ (localStorage) の キー

`console.saveData(key, value)` の key は **`<id>.` で はじめる** (例: `puzzle.save`, `puzzle.records`)。
本体は `theme` `light` `sound` を つかっている (Web では どれも まえに `uriboy.` が ついて localStorage に はいる)。
やおよろず は むかしからの `yaoyorozu.save` を つかっている (かえない)。

## 4. ブランチと マージ

- カセットごとに ブランチを わける (例: `cart/puzzle`)
- main に いれる まえに `main` を とりこんで、ネイティブ テスト (`uriboy_headless`) が とおることを たしかめる
- main に push すると GitHub Pages に 公開される
