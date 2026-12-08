# Game List

A Qt Widgets desktop app (C++23) for keeping a library of games you played or want to play:
rate them, bookmark them, write comments, search / filter / sort, see statistics, and import / export CSV files.
Data is saved automatically to a CSV file and restored on the next start.

## Build (Qt 6 or Qt 5, CMake >= 3.20, a C++23 compiler: MSVC 2022 17.x, GCC 13+, Clang 16+)

    mkdir build && cd build
    cmake ..
    cmake --build .
    ./GameList        # the app
    ./core_tests      # 139 checks: classes, validation, boundaries, files, import
    ./gui_tests       # 28 GUI tests (Qt Test): dialog, tabs, bookmarks, import / export, restart
    ctest --output-on-failure

(In Qt Creator: open `CMakeLists.txt`, configure a kit, choose the Run target `GameList`, `core_tests` or `gui_tests`.)

## Using the app

* **Explore** tab: every game. **My Library**: games marked as played (with rating and comment).
  **Bookmarks**: games you want to play. **Statistics**: counts, average, highest / lowest rated.
* **Add game / Edit / rate / Toggle bookmark / Remove** buttons work on the selected row of the current tab.
* **File > Import CSV...** adds the games of a CSV file you choose (duplicates are skipped; a damaged file changes nothing).
  **File > Export CSV...** writes your library to a CSV file.
* Automatic saving: the app's data folder (`QStandardPaths::AppDataLocation`), file `games.csv`.
  If that file is damaged at start-up, a copy is kept as `games.csv.corrupt-<date>` and the app starts empty.
* CSV columns: `platform,title,genre,year,rating,comment,bookmarked,played,detail` (see `data/sample_games.csv`).
  Excel-style files (no quotes, `TRUE`/`FALSE`, UTF-8 BOM, Windows line endings) are accepted.

## Structure

| File(s) | Role |
|---|---|
| `Game.h/.cpp` | Abstract base class (pure virtual `platform()`, `platformDetail()`), `operator==`, `operator<`, friend `operator<<` |
| `PCGame`, `ConsoleGame` | Derived classes |
| `GameFactory` | Creates the right derived class from a platform name |
| `GameLibrary` | `std::vector<std::unique_ptr<Game>>`; add / replace / remove / search / filter / sort; template `filterIf` |
| `Statistics` | Counts, average, highest / lowest rated, games per genre |
| `FileManager` | CSV save / load / import, atomic save, line-numbered errors, backup of damaged files |
| `Validator`, `GameException.h` | Input validation and custom exception hierarchy |
| `MainWindow`, `EditGameDialog` | Qt Widgets GUI (tabs, File menu, add / edit dialog) |
| `tests/test_core.cpp`, `tests/test_gui.cpp` | Automated tests; `tests/TESTING.md` explains them and has exercises |
