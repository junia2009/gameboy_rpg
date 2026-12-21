cmake_minimum_required(VERSION 3.16)
project(uriboy CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(URIBOY_CORE_SOURCES
    src/core/screen.cpp
    src/core/art.cpp
    src/core/audio.cpp
    src/core/console.cpp
    src/core/scenes/boot_scene.cpp
    src/core/scenes/menu_scene.cpp
    src/core/scenes/settings_scene.cpp
    src/core/scenes/loading_scene.cpp
    src/carts/rpg/rpg_cart.cpp
    src/carts/rpg/gfx.cpp
    src/carts/rpg/game.cpp
    src/carts/rpg/world.cpp
    src/carts/rpg/ui.cpp
    src/carts/rpg/title_scene.cpp
    src/carts/rpg/intro_scene.cpp
    src/carts/rpg/field_scene.cpp
    src/carts/rpg/creatures.cpp
    src/carts/rpg/battle_scene.cpp
    src/carts/rpg/music.cpp
)

add_library(uriboy_core STATIC ${URIBOY_CORE_SOURCES})
target_include_directories(uriboy_core PUBLIC src)
if(NOT MSVC)
    target_compile_options(uriboy_core PRIVATE -Wall -Wextra)
endif()

if(EMSCRIPTEN)
    # Web 版: build/web/uriboy.js (wasm 埋め込み) を出力し、web/ の外装と一緒に dist/ へ
    add_executable(uriboy src/platform/web/main.cpp)
    target_link_libraries(uriboy PRIVATE uriboy_core)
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
    # ネイティブ版: ヘッドレスでスクリーンショットを撮るテスト
    add_executable(uriboy_headless src/platform/native/headless.cpp)
    target_link_libraries(uriboy_headless PRIVATE uriboy_core)
endif()
