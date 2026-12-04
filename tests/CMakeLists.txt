# ---------------------------------------------------------------------------
# Unit tests for battle_royale_core (doctest + CTest)
# ---------------------------------------------------------------------------

# doctest: single-header test framework (https://github.com/doctest/doctest), downloaded on first configure.
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)
set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(doctest
    URL      https://github.com/doctest/doctest/archive/refs/tags/v2.5.3.tar.gz
    URL_HASH SHA256=174ebc4e769928959614789c5b4e9c3d0a0f81a62bb608756b127bfebfb21331
)
FetchContent_MakeAvailable(doctest)
include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)

add_executable(BattleRoyaleTests
    TestHelpers.hpp
    CharacterTests.cpp
    GameTests.cpp
    RandomPlayTests.cpp
    WorldTests.cpp
)
target_link_libraries(BattleRoyaleTests PRIVATE battle_royale_core doctest::doctest_with_main br_warnings)
set_target_properties(BattleRoyaleTests PROPERTIES CXX_EXTENSIONS OFF)

get_target_property(BR_TEST_SOURCES BattleRoyaleTests SOURCES)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${BR_TEST_SOURCES})

# Register every TEST_CASE as its own CTest test, labelled with its TEST_SUITE.
doctest_discover_tests(BattleRoyaleTests ADD_LABELS 1)
