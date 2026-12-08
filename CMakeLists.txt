cmake_minimum_required(VERSION 3.20)
project(GameList VERSION 0.9 LANGUAGES CXX)

# C++23 (requires CMake >= 3.20; MSVC uses /std:c++latest, GCC/Clang use -std=c++23)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets Test)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Test)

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

# ---- GUI library (shared by the app and the GUI tests) ----
add_library(gamelist_gui STATIC
    src/MainWindow.h        src/MainWindow.cpp
    src/EditGameDialog.h    src/EditGameDialog.cpp
)
target_link_libraries(gamelist_gui PUBLIC gamelist_core Qt${QT_VERSION_MAJOR}::Widgets)

# ---- Qt Widgets application ----
add_executable(GameList src/main.cpp)
target_link_libraries(GameList PRIVATE gamelist_gui)

# ---- Tests ----
enable_testing()

add_executable(core_tests tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE gamelist_core)
add_test(NAME core_tests COMMAND core_tests)

add_executable(gui_tests tests/test_gui.cpp)
target_link_libraries(gui_tests PRIVATE gamelist_gui Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME gui_tests COMMAND gui_tests)
