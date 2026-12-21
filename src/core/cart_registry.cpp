#include "cart_registry.h"

#include <algorithm>
#include <cstring>

#include "console.h"

namespace uri {

namespace {
std::vector<CartridgeEntry>& entries() {
    static std::vector<CartridgeEntry> e;  // ほかの static より さきに つくられるよう 関数の なかに おく
    return e;
}
}  // namespace

CartridgeRegistrar::CartridgeRegistrar(int order, const char* id, CartridgeFactory make) {
    entries().push_back({order, id, make});
}

std::vector<CartridgeEntry> registeredCartridges() {
    std::vector<CartridgeEntry> out = entries();
    std::sort(out.begin(), out.end(), [](const CartridgeEntry& a, const CartridgeEntry& b) {
        return a.order != b.order ? a.order < b.order : std::strcmp(a.id, b.id) < 0;
    });
    return out;
}

void insertRegisteredCartridges(Console& console) {
    for (const auto& e : registeredCartridges()) console.insertCartridge(e.make());
}

}  // namespace uri
