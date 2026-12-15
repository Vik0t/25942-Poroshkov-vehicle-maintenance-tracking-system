include(FetchContent)

if(MSVC AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    option(STO_FETCH_DEPS "Download Qt and SQLite for MSVC x64" ON)
endif()

if(STO_FETCH_DEPS)
    include("${CMAKE_CURRENT_LIST_DIR}/WindowsQt.cmake")
else()
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    find_package(SQLite3 QUIET)
endif()

if(TARGET SQLite3::SQLite3)
    set(sqlite_target SQLite3::SQLite3)
elseif(TARGET SQLite::SQLite3)
    # CMake before 4.3 used a different name for the imported target.
    set(sqlite_target SQLite::SQLite3)
else()
    FetchContent_Declare(sqlite
        URL https://www.sqlite.org/2025/sqlite-amalgamation-3500400.zip
        URL_HASH SHA256=1d3049dd0f830a025a53105fc79fd2ab9431aea99e137809d064d8ee8356b032)
    FetchContent_MakeAvailable(sqlite)
    add_library(sto_sqlite STATIC "${sqlite_SOURCE_DIR}/sqlite3.c")
    target_include_directories(sto_sqlite PUBLIC "${sqlite_SOURCE_DIR}")
    set(sqlite_target sto_sqlite)
endif()
