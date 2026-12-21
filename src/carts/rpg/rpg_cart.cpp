#include "../../core/cart_registry.h"
#include "rpg_cart.h"

#include "../../core/screen.h"
#include "scenes.h"

namespace uri::rpg {

namespace {

const Sprite& labelArt() {
    // ラベル絵: ゆうやけ空の とりい と ちびがみ
    static const Sprite s = Sprite::fromArt({
        "00000000000000000000000000",
        "00111111111111111111111100",
        "00022222222222222222222000",
        "00000200000000000000200000",
        "00002222222222222222220000",
        "00000200000066600000200000",
        "11111211111667661111211111",
        "11111211111666661111211111",
        "33333233333366633333233333",
        "44444244444444444444244444",
        "44444444444444444444444444",
        "45454545454545454545454545",
        "44444444444444444444444444",
    }, {hex(0xF8B878), hex(0xE89060), hex(0xE04830), hex(0x6A5C98), hex(0x2E5048), hex(0x447060),
        hex(0xFFFFFF), hex(0x302830)});
    return s;
}

class RpgCartridge final : public Cartridge {
public:
    std::string_view title() const override { return "やおよろず"; }
    std::string_view description() const override { return "ちびがみと さとやまの ものがたり\nA:きどう"; }
    const Sprite& label() const override { return labelArt(); }
    std::unique_ptr<Scene> boot() override { return makeTitle(); }
};

}  // namespace

std::unique_ptr<Cartridge> makeCartridge() { return std::make_unique<RpgCartridge>(); }

// 本体に とうろく (メニューの いちばん ひだり)
URI_REGISTER_CARTRIDGE(10, "rpg", makeCartridge);

}  // namespace uri::rpg
