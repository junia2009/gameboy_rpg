// カセットの とうろく。
// カセットは じぶんの .cpp の なかで URI_REGISTER_CARTRIDGE を かくだけで 本体に ささる。
// (本体や プラットフォームの コードを さわらなくてよいので、べつべつに つくった カセットが ぶつからない)
#pragma once

#include <memory>
#include <vector>

#include "scene.h"

namespace uri {

class Console;

using CartridgeFactory = std::unique_ptr<Cartridge> (*)();

struct CartridgeEntry {
    int order;          // メニューに ならぶ じゅん (ちいさい ほうが ひだり)。おなじなら id の じゅん
    const char* id;     // カセットの id (フォルダ名と おなじに する。セーブの キーの まえにも つける)
    CartridgeFactory make;
};

// とうろくされた カセット (order, id の じゅんに ならべて かえす)
std::vector<CartridgeEntry> registeredCartridges();
// とうろくされた カセットを ぜんぶ ささす
void insertRegisteredCartridges(Console& console);

struct CartridgeRegistrar {
    CartridgeRegistrar(int order, const char* id, CartridgeFactory make);
};

}  // namespace uri

#define URI_CART_CONCAT2(a, b) a##b
#define URI_CART_CONCAT(a, b) URI_CART_CONCAT2(a, b)
// 例: URI_REGISTER_CARTRIDGE(10, "rpg", uri::rpg::makeCartridge);
#define URI_REGISTER_CARTRIDGE(ORDER, ID, FACTORY) \
    static const ::uri::CartridgeRegistrar URI_CART_CONCAT(uriCartRegistrar_, __LINE__)(ORDER, ID, FACTORY)
