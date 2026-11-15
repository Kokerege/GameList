cmake_minimum_required(VERSION 3.16)
project(GameList VERSION 0.7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets)

# ---- Core (no GUI): model, validation, statistics, file persistence ----
add_library(gamelist_core STATIC
    src/GameException.h
    src/Game.h            src/Game.cpp
    src/PCGame.h          src/PCGame.cpp
    src/ConsoleGame.h     src/ConsoleGame.cpp
    src/GameFactory.h     src/GameFactory.cpp
    src/Validator.h       src/Validator.cpp
    src/GameLibrary.h     src/GameLibrary.cpp
    src/Statistics.h      src/Statistics.cpp
    src/FileManager.h     src/FileManager.cpp
)
target_include_directories(gamelist_core PUBLIC src)
target_link_libraries(gamelist_core PUBLIC Qt${QT_VERSION_MAJOR}::Core)

# ---- Qt Widgets application ----
add_executable(GameList
    src/main.cpp
    src/MainWindow.h        src/MainWindow.cpp
    src/EditGameDialog.h    src/EditGameDialog.cpp
)
target_link_libraries(GameList PRIVATE gamelist_core Qt${QT_VERSION_MAJOR}::Widgets)

# ---- Console tests for the core logic ----
enable_testing()
add_executable(core_tests tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE gamelist_core)
add_test(NAME core_tests COMMAND core_tests)
