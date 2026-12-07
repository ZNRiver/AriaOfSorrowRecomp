cmake_minimum_required(VERSION 3.20)
project(AriaOfSorrowRecomp
    VERSION 1.0.0
    DESCRIPTION "Castlevania: Aria of Sorrow (GBA) Static Recompilation"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# ------------------------------------------------------------------------------
# Dependencies (fetched automatically via FetchContent)
# ------------------------------------------------------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-2.30.10
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(SDL2 nlohmann_json)

FetchContent_GetProperties(stb)
if(NOT stb_POPULATED)
    FetchContent_Populate(stb)
endif()

if(NOT ANDROID)
    find_package(OpenGL REQUIRED)
endif()

# ------------------------------------------------------------------------------
# Unified AriaOfSorrowRecomp GUI Launcher + Static Recompiler + GBA Runtime
# ------------------------------------------------------------------------------
set(AOS_SOURCES
    # UI, Launcher, Settings, Input, Touch Controls & Localization
    src/main.cpp
    src/core/app.cpp
    src/core/config.cpp
    src/core/localization.cpp
    src/core/recomp_hooks.cpp
    src/input/input_manager.cpp
    src/platform/file_dialog.cpp
    src/ui/theme.cpp
    src/ui/texture.cpp
    src/ui/effects.cpp
    src/ui/widgets.cpp
    src/ui/touch_controls.cpp
    src/ui/screens/launcher_screen.cpp
    src/ui/screens/settings_modal.cpp

    # Built-in GBA ARM/Thumb -> x86_64 Static Recompiler & WASM C++20 Codegen
    recompiler/rom_analyzer.cpp
    recompiler/arm_thumb_to_x64.cpp
    recompiler/arm_thumb_codegen.cpp

    # Native GBA Runtime (CPU, PPU, APU, Bus, BIOS, AOT Loader)
    runtime/aot_loader.cpp
    runtime/gba_ppu.cpp
    runtime/gba_apu.cpp
    runtime/gba_bus.cpp
    runtime/gba_bios.cpp
    runtime/gba_cpu.cpp

    # Dear ImGui (bundled in third_party/imgui)
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/backends/imgui_impl_sdl2.cpp
    third_party/imgui/backends/imgui_impl_opengl3.cpp
)

if(ANDROID)
    # SDLActivity loads libmain.so on Android
    add_library(main SHARED ${AOS_SOURCES})
    set(AOS_TARGET main)
elseif(WIN32)
    add_executable(AriaOfSorrowRecomp WIN32 ${AOS_SOURCES})
    set(AOS_TARGET AriaOfSorrowRecomp)
else()
    add_executable(AriaOfSorrowRecomp ${AOS_SOURCES})
    set(AOS_TARGET AriaOfSorrowRecomp)
endif()

target_include_directories(${AOS_TARGET} PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/recompiler"
    "${CMAKE_SOURCE_DIR}/runtime"
    "${CMAKE_SOURCE_DIR}/third_party/imgui"
    "${CMAKE_SOURCE_DIR}/third_party/imgui/backends"
    "${stb_SOURCE_DIR}"
)

if(ANDROID)
    target_link_libraries(${AOS_TARGET} PRIVATE
        SDL2::SDL2-static
        nlohmann_json::nlohmann_json
        GLESv3
        EGL
        android
        log
    )
else()
    target_link_libraries(${AOS_TARGET} PRIVATE
        SDL2::SDL2main
        SDL2::SDL2-static
        nlohmann_json::nlohmann_json
        OpenGL::GL
    )
endif()

if(WIN32)
    target_compile_definitions(${AOS_TARGET} PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        _CRT_SECURE_NO_WARNINGS
        _ALLOW_COMPILER_AND_STL_VERSION_MISMATCH
        IMGUI_DISABLE_SSE
    )
    target_link_libraries(${AOS_TARGET} PRIVATE
        winmm
        comdlg32
        ole32
        shell32
    )
    if(MSVC)
        target_compile_options(${AOS_TARGET} PRIVATE /utf-8)
        target_link_options(${AOS_TARGET} PRIVATE "/STACK:8388608")
    else()
        target_link_options(${AOS_TARGET} PRIVATE "-Wl,/STACK:8388608")
    endif()
elseif(NOT ANDROID)
    find_package(Threads REQUIRED)
    target_link_libraries(${AOS_TARGET} PRIVATE Threads::Threads dl)
endif()

if(NOT ANDROID)
    add_custom_command(TARGET ${AOS_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:${AOS_TARGET}>/assets"
        COMMENT "Copying AriaOfSorrowRecomp assets directory..."
    )
endif()
