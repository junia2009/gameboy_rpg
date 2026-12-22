#!/usr/bin/env bash
# Web 版をビルドして dist/ に出力する。
#   前提: Emscripten (emcmake / em++) が PATH にあること
#   使い方: ./build_web.sh   ->  dist/ をそのまま静的サーバに置けば遊べる
set -euo pipefail
cd "$(dirname "$0")"

emcmake cmake -S . -B build/web -DCMAKE_BUILD_TYPE=Release
cmake --build build/web -j"$(nproc 2>/dev/null || echo 4)"

rm -rf dist
mkdir -p dist
cp -r web/. dist/
rm -f dist/guide/template.html  # こうりゃくぼんの ひながた (公開しない)
cp build/web/uriboy.js dist/
# CSS / JS の URL に版をつけて、スマホのキャッシュに古いファイルが残っても混ざらないようにする
VER="$(git rev-parse --short HEAD 2>/dev/null || date +%s)-$(date +%s)"
sed -i -e "s|href=\"style.css\"|href=\"style.css?v=$VER\"|" \
       -e "s|src=\"uriboy.js\"|src=\"uriboy.js?v=$VER\"|" \
       -e "s|src=\"shell.js\"|src=\"shell.js?v=$VER\"|" dist/index.html
# GitHub Pages で Jekyll 処理をさせない
touch dist/.nojekyll
echo "built -> dist/"
