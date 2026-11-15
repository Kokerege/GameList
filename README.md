# Game List

A Qt Widgets desktop app (C++17) for keeping a library of games you played or want to play:
rate them, bookmark them, write comments, search / filter / sort, and see statistics.
Data is saved automatically to a CSV file and restored on the next start.

## Build (Qt 6 or Qt 5, CMake >= 3.16)

    mkdir build && cd build
    cmake ..
    cmake --build .
    ./GameList        # the app
    ./core_tests      # console tests for the non-GUI logic

(In Qt Creator: open `CMakeLists.txt`, configure a kit, press Run.)

Saved data location: the app's data folder (`QStandardPaths::AppDataLocation`), file `games.csv`.
`data/sample_games.csv` shows the file format; copy it there to start with a few games.

## Structure

| File(s) | Role |
|---|---|
| `Game.h/.cpp` | Abstract base class (pure virtual `platform()`, `platformDetail()`), `operator==`, `operator<`, friend `operator<<` |
| `PCGame`, `ConsoleGame` | Derived classes |
| `GameFactory` | Creates the right derived class from a platform name |
| `GameLibrary` | `std::vector<std::unique_ptr<Game>>`; add / replace / remove / search / filter / sort; template `filterIf` |
| `Statistics` | Counts, average, highest / lowest rated, games per genre |
| `FileManager` | CSV save / load (atomic save, line-numbered errors) |
| `Validator`, `GameException.h` | Input validation and custom exception hierarchy |
| `MainWindow`, `EditGameDialog` | Qt Widgets GUI |
| `tests/test_core.cpp` | Console tests (55 checks) |
