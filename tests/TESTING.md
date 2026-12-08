# Tests explained

There are two test programs. Both build with the project (`core_tests`, `gui_tests`) and can be run from
Qt Creator by choosing them as the Run target, or with `ctest` from the build folder.

| Program | File | What it tests | Count |
|---|---|---|---|
| `core_tests` | `test_core.cpp` | Everything except the windows: classes, validation, library, statistics, CSV files | 139 checks |
| `gui_tests` | `test_gui.cpp` | The real window and dialog: typing, clicking, tabs, import/export | 28 tests |

## 1. How `core_tests` works

```cpp
CHECK(lib.size() == 1);                                           // must be true
CHECK(throws<ValidationException>([&] { lib.add(pc("", "RPG", 2020)); }));   // must throw this exception
```
* `CHECK(condition)` counts one check. If the condition is false it prints `FAIL line N` and the program ends with an error.
* `throws<Exception>(code)` runs the code and answers **true only if that exact exception type is thrown**.
  Used for "bad input must be rejected" tests.
* `noThrow(code)` answers true if nothing is thrown. Used for "this value is allowed" tests.
* Each `testXxx()` function groups related checks; `main()` calls them all and prints `N/N checks passed`.

### Test groups
| Function | Idea |
|---|---|
| `testPolymorphism` | PC and console games behave differently through the same `Game` pointer; `operator<<` works |
| `testValidation`, `testBoundaryValues` | Each rule at, just inside and just outside its limit (year 1957/1958/2100/2101, rating -1/0/10/11, title 100/101 characters, comment 500/501) |
| `testDuplicatesAndRemove`, `testLibraryBoundaries` | Same title + same platform is a duplicate; invalid indexes throw; empty library; sort ties keep insertion order |
| `testSearchFilterSort`, `testStatistics` | Search, genre filter, sort, played/bookmarked filters, average/highest/lowest, all-unrated case |
| `testFiles`, `testRestartCycles` | Saving and loading gives the same data (commas, quotes, line breaks, Turkish letters); saving what was loaded changes nothing |
| `testCorruptedFiles` | 15+ kinds of damaged file are rejected with a line number and the library stays unchanged; odd-but-valid files (Excel style, BOM, CRLF) are accepted |
| `testMissingFilesAndSaveErrors` | Missing file on start = empty library; missing import file = error; save into an impossible folder = error; backup of a damaged file |
| `testImport` | Import adds new games, skips duplicates, never overwrites, and a single bad line imports nothing |
| `testCppStandard` | The compiler really is in C++23 mode |

## 2. How `gui_tests` works (Qt Test)

Each `private slots:` function is one test. `QCOMPARE(actual, expected)` and `QVERIFY(condition)` are the checks.
A test builds a `MainWindow` with a **temporary data file**, so your real games are never touched.

Two helper classes deal with pop-up windows, which would otherwise block the test:
* `ModalCloser` - waits for the next message box, remembers its text, clicks OK / Yes / No.
* `DialogDriver` - waits for the Add/Edit dialog and runs your steps in it (`fill(...)`, `clickSave`, `clickCancel`).
  If you forget to close the dialog it cancels it, so a test can never hang.

Pattern of a typical test:
```cpp
ModalCloser closer;                                   // 1. get ready for a message box
DialogDriver driver({[](EditGameDialog* d) {          // 2. say what to do in the dialog
    fill(d, "PC", "", "RPG", 2020); clickSave(d); }});
click(w, "addButton");                                // 3. click the real button
QVERIFY(closer.seen);                                 // 4. a message box really appeared
QCOMPARE(w.gameCount(), std::size_t(0));              // 5. nothing was added
```
Widgets are found by `objectName` (set in `MainWindow.cpp` and `EditGameDialog.cpp`), e.g. `"exploreTable"`, `"bookmarksTable"`, `"searchEdit"`.

## 3. Your turn: change the tests yourself

Do these without copying from anywhere, run the tests after each one, and be ready to explain what happened.

1. **Change a limit.** In `Validator.h` change `MaxTitleLength` from 100 to 80. Run `core_tests`: which checks fail and why?
   Fix the *tests* (not the validator) so they pass again. Which lines did you change, and why those?
2. **Add a boundary test.** In `testBoundaryValues` add checks that a comment of exactly 500 characters is accepted
   *in the GUI* (hint: copy `tooLongCommentIsRejected`, use 500 instead of 501, expect no message box).
3. **Add a corrupted-file case.** In `testCorruptedFiles` add a file whose `played` column is `2`.
   Predict the error message before you run it.
4. **Break the code on purpose** (a "mutation"). In `GameLibrary.cpp` change `<` to `>` in the year sort and run both programs.
   Which tests catch it? Undo it.
5. **Write a new GUI test** `searchIsNotCaseSensitiveForGenre`: seed three games, type `roguelike` in lower case, expect one row.
6. **Explain out loud:** why does `FileManager::import` read the whole file before adding anything? Which test proves it?

## 4. Run them

* Qt Creator: choose the Run target `core_tests` or `gui_tests` and press Run; read *Application Output*.
* Terminal (from the build folder): `ctest --output-on-failure`
