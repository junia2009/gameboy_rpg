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
cp build/web/uriboy.js dist/
# GitHub Pages で Jekyll 処理をさせない
touch dist/.nojekyll
echo "built -> dist/"
