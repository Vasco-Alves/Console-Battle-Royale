cmake_minimum_required(VERSION 3.21)

project(ConsoleBattleRoyale
    VERSION 1.0.0
    DESCRIPTION "Turn-based battle royale for the terminal"
    LANGUAGES CXX
)

# Emit compile_commands.json for clangd and other tooling (ignored by Visual Studio generators).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Unit tests are built by default when this is the top-level project (downloads doctest).
option(BR_BUILD_TESTS "Build the unit tests" ${PROJECT_IS_TOP_LEVEL})

# Single-config generators (Makefiles, Ninja) default to Release when no build type is given.
# Multi-config generators (Visual Studio, Xcode) pick the configuration at build time instead.
get_property(BR_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT BR_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
include(FetchContent)

# Use the archive's extraction time as file timestamps (avoids a CMake warning).
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

# CMake 3.30+: download dependencies directly instead of through a separate sub-build.
# Faster on Windows, and a sub-build would keep its own generator in its own cache, so
# deleting the main cache to switch generators (e.g. Visual Studio <-> Ninja) would not be enough.
if(POLICY CMP0168)
    cmake_policy(SET CMP0168 NEW)
endif()

# FTXUI: terminal UI library (https://github.com/ArthurSonzogni/FTXUI), downloaded on first configure.
set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(ftxui
    URL      https://github.com/ArthurSonzogni/FTXUI/archive/refs/tags/v7.0.3.tar.gz
    URL_HASH SHA256=e7c62ffe19009759821b4f0f8df7f2a6fb83784c3a9f1477d81f56d3ee723c88
)
FetchContent_MakeAvailable(ftxui)

# ---------------------------------------------------------------------------
# Warnings shared by our own targets (not applied to dependencies)
# ---------------------------------------------------------------------------
add_library(br_warnings INTERFACE)
if(MSVC)
    # /utf-8: sources are UTF-8. /permissive-: standards conformance.
    target_compile_options(br_warnings INTERFACE /W4 /permissive- /utf-8)
else()
    target_compile_options(br_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

set(BR_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# battle_royale_core: game rules and state, no terminal I/O
# ---------------------------------------------------------------------------
add_library(battle_royale_core STATIC
    ${BR_SRC}/core/Game.cpp
    ${BR_SRC}/core/Game.hpp
    ${BR_SRC}/core/GameConfig.hpp
    ${BR_SRC}/core/GameObject.hpp
    ${BR_SRC}/core/GameTypes.hpp
    ${BR_SRC}/core/SafeZoneManager.cpp
    ${BR_SRC}/core/SafeZoneManager.hpp

    ${BR_SRC}/entities/Character.cpp
    ${BR_SRC}/entities/Character.hpp
    ${BR_SRC}/entities/PlayerFactory.cpp
    ${BR_SRC}/entities/PlayerFactory.hpp
    ${BR_SRC}/entities/classes/Assassin.cpp
    ${BR_SRC}/entities/classes/Assassin.hpp
    ${BR_SRC}/entities/classes/Ranger.cpp
    ${BR_SRC}/entities/classes/Ranger.hpp
    ${BR_SRC}/entities/classes/Warrior.cpp
    ${BR_SRC}/entities/classes/Warrior.hpp

    ${BR_SRC}/items/Ability.cpp
    ${BR_SRC}/items/Ability.hpp
    ${BR_SRC}/items/Armor.hpp
    ${BR_SRC}/items/Consumable.hpp
    ${BR_SRC}/items/Weapon.hpp
    ${BR_SRC}/items/abilities/ClassAbilities.cpp
    ${BR_SRC}/items/abilities/ClassAbilities.hpp
    ${BR_SRC}/items/consumables/ConcreteConsumables.cpp
    ${BR_SRC}/items/consumables/ConcreteConsumables.hpp
    ${BR_SRC}/items/factories/ArmorFactory.cpp
    ${BR_SRC}/items/factories/ArmorFactory.hpp
    ${BR_SRC}/items/factories/ConsumableFactory.cpp
    ${BR_SRC}/items/factories/ConsumableFactory.hpp
    ${BR_SRC}/items/factories/WeaponFactory.cpp
    ${BR_SRC}/items/factories/WeaponFactory.hpp

    ${BR_SRC}/map/LootGenerator.cpp
    ${BR_SRC}/map/LootGenerator.hpp
    ${BR_SRC}/map/Map.cpp
    ${BR_SRC}/map/Map.hpp
    ${BR_SRC}/map/MapGenerator.cpp
    ${BR_SRC}/map/MapGenerator.hpp
)
target_include_directories(battle_royale_core PUBLIC ${BR_SRC})
target_compile_features(battle_royale_core PUBLIC cxx_std_17)
target_link_libraries(battle_royale_core PRIVATE br_warnings)

# ---------------------------------------------------------------------------
# BattleRoyale: the terminal front-end (FTXUI)
# ---------------------------------------------------------------------------
add_executable(BattleRoyale
    ${BR_SRC}/main.cpp
    ${BR_SRC}/ui/GameView.cpp
    ${BR_SRC}/ui/GameView.hpp
    ${BR_SRC}/ui/TerminalUI.cpp
    ${BR_SRC}/ui/TerminalUI.hpp
)
target_link_libraries(BattleRoyale PRIVATE battle_royale_core ftxui::component br_warnings)

set_target_properties(battle_royale_core BattleRoyale PROPERTIES CXX_EXTENSIONS OFF)

# Mirror the folder layout in IDE project trees.
get_target_property(BR_CORE_SOURCES battle_royale_core SOURCES)
get_target_property(BR_APP_SOURCES BattleRoyale SOURCES)
source_group(TREE ${BR_SRC} FILES ${BR_CORE_SOURCES} ${BR_APP_SOURCES})

# Make F5 in a generated Visual Studio solution run the game instead of ALL_BUILD.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT BattleRoyale)

# ---------------------------------------------------------------------------
# Tests (run with: ctest --preset debug|release)
# ---------------------------------------------------------------------------
if(BR_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
