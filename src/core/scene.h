// 画面 (シーン) とカセットの基底クラス
#pragma once

#include <memory>
#include <string_view>

#include "screen.h"

namespace uri {

class Console;

class Scene {
public:
    virtual ~Scene() = default;
    virtual void enter(Console&) {}
    virtual void update(Console& console) = 0;
    virtual void draw(Console& console, Screen& screen) = 0;
};

// うりぼーいに差し込むゲームカセット。
// 新しいゲームはこれを継承して作り、Console に登録する。
class Cartridge {
public:
    virtual ~Cartridge() = default;
    virtual std::string_view title() const = 0;        // メニューでの名前
    virtual std::string_view description() const = 0;  // メニュー下の説明
    virtual const Sprite& label() const = 0;            // カセットのラベル絵 (18x14 程度)
    virtual std::unique_ptr<Scene> boot() = 0;          // ゲームの最初のシーン
};

}  // namespace uri
