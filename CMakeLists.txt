cmake_minimum_required(VERSION 3.16)
project(uriboy CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------- 本体 (うりぼーい)
set(URIBOY_CORE_SOURCES
    src/core/screen.cpp
    src/core/art.cpp
    src/core/audio.cpp
    src/core/console.cpp
    src/core/cart_registry.cpp
    src/core/scenes/boot_scene.cpp
    src/core/scenes/menu_scene.cpp
    src/core/scenes/settings_scene.cpp
    src/core/scenes/loading_scene.cpp
)
add_library(uriboy_core STATIC ${URIBOY_CORE_SOURCES})
target_include_directories(uriboy_core PUBLIC src)

# ---------------------------------------------------------------- カセット
# src/carts/<id>/ の .cpp は ここに かかなくても じどうで あつまる。
# *_test.cpp は ヘッドレス テスト用 (ネイティブ だけ)。
file(GLOB_RECURSE URIBOY_CART_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/carts/*.cpp)
set(URIBOY_CART_TESTS ${URIBOY_CART_SOURCES})
list(FILTER URIBOY_CART_SOURCES EXCLUDE REGEX "_test\\.cpp$")
list(FILTER URIBOY_CART_TESTS INCLUDE REGEX "_test\\.cpp$")
# OBJECT ライブラリに するのは、カセットの じこ とうろく (static の オブジェクト) を
# リンカに すてられないように するため
add_library(uriboy_carts OBJECT ${URIBOY_CART_SOURCES})
target_link_libraries(uriboy_carts PUBLIC uriboy_core)

if(NOT MSVC)
    target_compile_options(uriboy_core PRIVATE -Wall -Wextra)
    target_compile_options(uriboy_carts PRIVATE -Wall -Wextra)
endif()

if(EMSCRIPTEN)
    # Web 版: build/web/uriboy.js (wasm 埋め込み) を出力し、web/ の外装と一緒に dist/ へ
    add_executable(uriboy src/platform/web/main.cpp)
    target_link_libraries(uriboy PRIVATE uriboy_carts uriboy_core)
    target_link_options(uriboy PRIVATE
        -sMODULARIZE=1
        -sEXPORT_NAME=createUriboy
        -sSINGLE_FILE=1
        -sENVIRONMENT=web
        -sALLOW_MEMORY_GROWTH=0
        -sEXPORTED_FUNCTIONS=_uri_init,_uri_set_power,_uri_set_buttons,_uri_step,_uri_lcd_buffer,_uri_lcd_width,_uri_lcd_height,_uri_is_powered,_uri_toggle_light,_uri_light
        -sEXPORTED_RUNTIME_METHODS=HEAPU8
    )
else()
    # ネイティブ版: ヘッドレスでスクリーンショットを撮るテスト (本体 + カセットごとの テスト)
    add_executable(uriboy_headless
        src/platform/native/headless.cpp
        src/platform/native/cart_test.cpp
        ${URIBOY_CART_TESTS}
    )
    target_link_libraries(uriboy_headless PRIVATE uriboy_carts uriboy_core)
    if(NOT MSVC)
        target_compile_options(uriboy_headless PRIVATE -Wall -Wextra)
    endif()
    # やおよろず こうりゃくぼん の そざいを かきだす ツール (tools/guide/build_guide.py が つかう)
    add_executable(uriboy_guide src/platform/native/rpg_guide_export.cpp)
    target_link_libraries(uriboy_guide PRIVATE uriboy_carts uriboy_core)
endif()
