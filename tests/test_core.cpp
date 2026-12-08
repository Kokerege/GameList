// Console tests for the non-GUI part of Game List.
#include <iostream>
#include <sstream>
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include "ConsoleGame.h"
#include "FileManager.h"
#include "GameException.h"
#include "GameFactory.h"
#include "GameLibrary.h"
#include "PCGame.h"
#include "Statistics.h"
#include "Validator.h"

static int g_failed = 0;
static int g_total = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_total;                                                               \
        if (!(cond)) { ++g_failed; std::cout << "  FAIL line " << __LINE__ << ": " #cond "\n"; } \
    } while (0)

template <typename Ex, typename Fn>
static bool throws(Fn fn) {
    try { fn(); } catch (const Ex&) { return true; } catch (...) { return false; }
    return false;
}

static std::unique_ptr<Game> pc(const QString& title, const QString& genre, int year, int rating = 0,
                                bool played = false, const QString& comment = {}) {
    GameInfo i; i.title = title; i.genre = genre; i.releaseYear = year; i.rating = rating;
    i.played = played; i.comment = comment;
    return makeGame("PC", i, "Steam");
}
static std::unique_ptr<Game> console(const QString& title, const QString& genre, int year, int rating = 0,
                                     bool played = false) {
    GameInfo i; i.title = title; i.genre = genre; i.releaseYear = year; i.rating = rating; i.played = played;
    return makeGame("Console", i, "Switch");
}

static void testPolymorphism() {
    std::cout << "polymorphism / abstract class\n";
    GameLibrary lib;
    lib.add(pc("Hades", "Roguelike", 2020, 9, true));
    lib.add(console("Zelda", "Adventure", 2017, 10, true));
    CHECK(lib.at(0).platform() == "PC");
    CHECK(lib.at(1).platform() == "Console");
    CHECK(lib.at(1).platformDetail() == "Switch");
    std::ostringstream os; os << lib.at(0);
    CHECK(os.str().find("Hades") != std::string::npos);     // friend operator<<
    CHECK(throws<ValidationException>([] { makeGame("Phone", GameInfo{}, ""); }));
}

static void testValidation() {
    std::cout << "validation\n";
    GameLibrary lib;
    CHECK(throws<ValidationException>([&] { lib.add(pc("", "RPG", 2020)); }));
    CHECK(throws<ValidationException>([&] { lib.add(pc("   ", "RPG", 2020)); }));
    CHECK(throws<ValidationException>([&] { lib.add(pc("A", "", 2020)); }));
    CHECK(throws<ValidationException>([&] { lib.add(pc("A", "RPG", 1800)); }));
    CHECK(throws<ValidationException>([&] { lib.add(pc("A", "RPG", 3000)); }));
    CHECK(throws<ValidationException>([&] { lib.add(pc("A", "RPG", 2020, 11)); }));
    CHECK(throws<ValidationException>([&] { lib.add(pc("A", "RPG", 2020, -1)); }));
    CHECK(lib.empty());
    lib.add(pc("Portal", "Puzzle", 2007, 9));
    CHECK(lib.size() == 1);
}

static void testDuplicatesAndRemove() {
    std::cout << "duplicates / replace / remove\n";
    GameLibrary lib;
    lib.add(pc("Celeste", "Platformer", 2018));
    CHECK(throws<DuplicateGameException>([&] { lib.add(pc("celeste", "Platformer", 2018)); }));
    lib.add(console("Celeste", "Platformer", 2018));   // same title, other platform is allowed
    CHECK(lib.size() == 2);
    lib.replace(0, pc("Celeste", "Platformer", 2018, 9, true));   // editing itself is not a duplicate
    CHECK(lib.at(0).rating() == 9);
    CHECK(throws<DuplicateGameException>([&] { lib.replace(0, console("Celeste", "Platformer", 2018)); }));
    lib.removeAt(1);
    CHECK(lib.size() == 1);
    CHECK(throws<NotFoundException>([&] { lib.removeAt(5); }));
    CHECK(throws<NotFoundException>([&] { lib.at(5); }));
}

static void testSearchFilterSort() {
    std::cout << "search / filter / sort\n";
    GameLibrary lib;
    lib.add(pc("Hades", "Roguelike", 2020, 9, true, "great combat"));
    lib.add(pc("Hollow Knight", "Metroidvania", 2017, 10, true));
    lib.add(console("Zelda", "Adventure", 2017, 8, true));
    lib.add(console("Bayonetta", "Action", 2009));

    CHECK(lib.search("ho").size() == 1);                 // only "Hollow Knight"
    CHECK(lib.search("COMBAT").size() == 1);             // comment search, case-insensitive
    CHECK(lib.search("").size() == 4);
    CHECK(lib.filterByGenre("adventure").size() == 1);
    CHECK(lib.filterByGenre("").size() == 4);
    CHECK(lib.genres().size() == 4);
    CHECK(lib.filterIf([](const Game& g) { return g.platform() == "Console"; }).size() == 2);

    LibraryQuery q; q.sortKey = SortKey::Rating; q.ascending = false;
    auto byRating = lib.query(q);
    CHECK(byRating.front()->title() == "Hollow Knight");
    CHECK(byRating.back()->title() == "Bayonetta");

    q = LibraryQuery{}; q.sortKey = SortKey::Year; q.ascending = true;
    CHECK(lib.query(q).front()->title() == "Bayonetta");

    q = LibraryQuery{}; q.playedOnly = true;
    CHECK(lib.query(q).size() == 3);

    q = LibraryQuery{}; q.sortKey = SortKey::Title;
    CHECK(lib.query(q).front()->title() == "Bayonetta");
    CHECK(*lib.query(q)[0] < *lib.query(q)[1]);          // operator<
}

static void testStatistics() {
    std::cout << "statistics\n";
    GameLibrary empty;
    CHECK(Statistics::compute(empty).total == 0);
    CHECK(Statistics::compute(empty).highest == nullptr);

    GameLibrary lib;
    lib.add(pc("A", "RPG", 2020, 9, true));
    lib.add(pc("B", "RPG", 2019, 5, true));
    lib.add(console("C", "Action", 2018));
    lib.at(2).setBookmarked(true);
    const StatsResult r = Statistics::compute(lib);
    CHECK(r.total == 3);
    CHECK(r.played == 2);
    CHECK(r.bookmarked == 1);
    CHECK(r.rated == 2);
    CHECK(r.averageRating == 7.0);
    CHECK(r.highest->title() == "A");
    CHECK(r.lowest->title() == "B");
    CHECK(r.genreCounts.at("RPG") == 2);
    CHECK(Statistics::report(lib).contains("Highest rated"));
}

static void testFiles() {
    std::cout << "file persistence\n";
    QTemporaryDir dir;
    const QString path = dir.filePath("sub/games.csv");

    GameLibrary lib;
    lib.add(pc("Tricky, \"Quoted\" Title", "Action, RPG", 2021, 7, true, "line one\nline two, with comma and \\ backslash"));
    lib.add(console("Plain", "Puzzle", 2010));
    lib.at(1).setBookmarked(true);
    FileManager::save(path, lib);

    GameLibrary loaded;
    CHECK(FileManager::load(path, loaded) == 2);
    CHECK(loaded.at(0).title() == "Tricky, \"Quoted\" Title");
    CHECK(loaded.at(0).genre() == "Action, RPG");
    CHECK(loaded.at(0).comment() == "line one\nline two, with comma and \\ backslash");
    CHECK(loaded.at(0).rating() == 7 && loaded.at(0).isPlayed());
    CHECK(loaded.at(1).platform() == "Console" && loaded.at(1).isBookmarked());

    GameLibrary none;
    CHECK(FileManager::load(dir.filePath("missing.csv"), none) == 0);   // first run

    QFile bad(dir.filePath("bad.csv"));
    bad.open(QIODevice::WriteOnly | QIODevice::Text);
    bad.write("platform,title,genre,year,rating,comment,bookmarked,played,detail\n\"PC\",\"Only\",\"Three\"\n");
    bad.close();
    GameLibrary keep;
    keep.add(pc("Keep me", "RPG", 2020));
    CHECK(throws<FileException>([&] { FileManager::load(dir.filePath("bad.csv"), keep); }));
    CHECK(keep.size() == 1);                                             // untouched after failed load

    CHECK(FileManager::parseCsvLine("\"a\",\"b,c\",\"d\"\"e\"") == QStringList({"a", "b,c", "d\"e"}));
}


// ===================== additional tests (boundaries, corrupted files, restarts, import) =====================

template <typename Fn>
static bool noThrow(Fn fn) {
    try { fn(); } catch (...) { return false; }
    return true;
}

static void writeRaw(const QString& path, const QByteArray& data) {
    QFile f(path);
    f.open(QIODevice::WriteOnly);
    f.write(data);
    f.close();
}

static QByteArray readRaw(const QString& path) {
    QFile f(path);
    f.open(QIODevice::ReadOnly);
    return f.readAll();
}

static const QByteArray kHeader = "platform,title,genre,year,rating,comment,bookmarked,played,detail\n";

static GameInfo makeInfo(const QString& title, int year = 2020, int rating = 0, const QString& comment = {}) {
    GameInfo i; i.title = title; i.genre = "RPG"; i.releaseYear = year; i.rating = rating; i.comment = comment;
    return i;
}

static void testCppStandard() {
    std::cout << "C++ standard\n";
#if defined(_MSVC_LANG)
    constexpr long lang = _MSVC_LANG;     // MSVC reports its own value
#else
    constexpr long lang = __cplusplus;
#endif
    std::cout << "  language value: " << lang << "  (C++20 = 202002, C++23 is higher)\n";
    CHECK(lang > 202002L);                // anything above C++20 means the compiler is in C++23 mode
}

static void testBoundaryValues() {
    std::cout << "boundary values\n";
    GameLibrary lib;
    // release year: 1958..2100
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo("Y1958", 1958), "Steam")); }));
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", makeInfo("Y1957", 1957), "Steam")); }));
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo("Y2100", 2100), "Steam")); }));
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", makeInfo("Y2101", 2101), "Steam")); }));
    // rating: 0..10
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo("R0", 2020, 0), "Steam")); }));
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo("R10", 2020, 10), "Steam")); }));
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", makeInfo("R11", 2020, 11), "Steam")); }));
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", makeInfo("R-1", 2020, -1), "Steam")); }));
    // title length: max 100 characters (after trimming)
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo(QString(100, 'a')), "Steam")); }));
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", makeInfo(QString(101, 'b')), "Steam")); }));
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo("  padded title  "), "Steam")); }));
    // comment length: max 500 characters
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo("C500", 2020, 0, QString(500, 'x')), "Steam")); }));
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", makeInfo("C501", 2020, 0, QString(501, 'x')), "Steam")); }));
    // genre must not be blank
    GameInfo noGenre = makeInfo("NoGenre"); noGenre.genre = "   ";
    CHECK(throws<ValidationException>([&] { lib.add(makeGame("PC", noGenre, "Steam")); }));
    // platform names: case-insensitive, unknown rejected, empty detail gets a default
    CHECK(makeGame("pc", makeInfo("lower"), "")->platformDetail() == "Steam");
    CHECK(makeGame("CONSOLE", makeInfo("upper"), "")->platformDetail() == "PlayStation 5");
    CHECK(throws<ValidationException>([] { makeGame("", makeInfo("x"), ""); }));
    // null pointer
    CHECK(throws<ValidationException>([&] { lib.add(std::unique_ptr<Game>()); }));
    // unicode titles
    CHECK(noThrow([&] { lib.add(makeGame("PC", makeInfo(QString::fromUtf8("\u0130stanbul \u015eampiyonu \u2605")), "Steam")); }));
}

static void testLibraryBoundaries() {
    std::cout << "library boundaries\n";
    GameLibrary lib;
    CHECK(lib.query(LibraryQuery{}).empty());               // empty library
    CHECK(lib.genres().empty());
    CHECK(lib.indexOf(nullptr) == -1);
    CHECK(throws<NotFoundException>([&] { lib.removeAt(0); }));

    lib.add(pc("A", "RPG", 2020, 9));
    lib.add(pc("B", "RPG", 2019, 9));
    lib.add(pc("C", "Action", 2018, 0));
    CHECK(lib.search("   ").size() == 3);                    // blank search = everything
    CHECK(lib.search("zzzz").empty());                       // no match
    CHECK(lib.filterByGenre("rpg").size() == 2);             // genre filter ignores case
    CHECK(throws<NotFoundException>([&] { lib.removeAt(3); }));            // index == size
    CHECK(throws<NotFoundException>([&] { lib.replace(3, pc("Z", "RPG", 2020)); }));
    CHECK(lib.indexOf(&lib.at(2)) == 2);

    LibraryQuery q; q.sortKey = SortKey::Rating; q.ascending = false;   // tie: A and B both 9
    auto sorted = lib.query(q);
    CHECK(sorted[0]->title() == "A" && sorted[1]->title() == "B");      // stable: keeps insertion order

    q = LibraryQuery{}; q.bookmarkedOnly = true;
    CHECK(lib.query(q).empty());
    lib.at(1).setBookmarked(true);
    CHECK(lib.query(q).size() == 1 && lib.query(q)[0]->title() == "B");

    const StatsResult r = Statistics::compute(lib);
    CHECK(r.highest->title() == "A" && r.lowest->title() == "A");       // equal ratings: first game wins

    GameLibrary unrated;
    unrated.add(pc("U", "RPG", 2020, 0));
    const StatsResult u = Statistics::compute(unrated);
    CHECK(u.rated == 0 && u.averageRating == 0.0 && u.highest == nullptr);
    CHECK(Statistics::report(unrated).contains("Rate some games"));

    auto taken = lib.takeAll();
    CHECK(taken.size() == 3 && lib.empty());
}

static void testCorruptedFiles() {
    std::cout << "corrupted files\n";
    QTemporaryDir dir;
    const QString path = dir.filePath("bad.csv");
    GameLibrary keep;
    keep.add(pc("Keep me", "RPG", 2020));

    auto loadFails = [&](const QByteArray& content, const QString& expectedText = {}) {
        writeRaw(path, content);
        GameLibrary target;
        target.add(pc("Keep me", "RPG", 2020));
        try {
            FileManager::load(path, target);
        } catch (const FileException& e) {
            const bool textOk = expectedText.isEmpty() || e.message().contains(expectedText);
            return textOk && target.size() == 1;      // library untouched after a failed load
        } catch (...) { return false; }
        return false;
    };

    CHECK(loadFails(kHeader + "\"PC\",\"Only\",\"Three\"\n", "Line 2"));                        // too few fields
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"2020\",\"5\",\"c\",\"0\",\"0\",\"Steam\",\"extra\"\n", "expected 9"));
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"abcd\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n", "not a number"));
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"2020\",\"five\",\"\",\"0\",\"0\",\"Steam\"\n", "not a number"));
    CHECK(loadFails(kHeader + "\"Phone\",\"A\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"x\"\n", "Unknown platform"));
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"2020\",\"11\",\"\",\"0\",\"0\",\"Steam\"\n", "Rating"));   // out of range
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"1800\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n", "year"));
    CHECK(loadFails(kHeader + "\"PC\",\"\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n", "Title"));
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"2020\",\"5\",\"\",\"maybe\",\"0\",\"Steam\"\n", "1 or 0"));
    CHECK(loadFails(kHeader + "\"PC\",\"A\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n"
                              "\"PC\",\"a\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n", "already in your library"));
    CHECK(loadFails(kHeader + "\"PC\",\"Unclosed,\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n"));   // broken quotes
    CHECK(loadFails(QByteArray("\x01\x02\xff\xfe garbage \x00\x00 not a csv\n", 28)));                  // binary junk
    CHECK(loadFails("this is just text\nwith two lines\n"));

    // error on a later line reports that line number
    CHECK(loadFails(kHeader + "\"PC\",\"Good\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n"
                              "\"PC\",\"Bad\",\"RPG\",\"xxxx\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n", "Line 3"));

    // files that are unusual but VALID
    GameLibrary ok;
    writeRaw(path, "");
    CHECK(FileManager::load(path, ok) == 0);                                  // empty file
    writeRaw(path, kHeader);
    CHECK(FileManager::load(path, ok) == 0);                                  // header only
    writeRaw(path, kHeader + "\n\n\"PC\",\"A\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n\n");
    CHECK(FileManager::load(path, ok) == 1);                                  // blank lines ignored
    writeRaw(path, "platform,title,genre,year,rating,comment,bookmarked,played,detail\r\n"
                   "PC,Hades,Roguelike,2020,9,Great,TRUE,FALSE,Steam\r\n"
                   "Console,Zelda,Adventure,2017,10,,0,1,Switch\r\n");
    CHECK(FileManager::load(path, ok) == 2);                                  // Windows line endings + Excel style
    CHECK(ok.at(0).isBookmarked() && !ok.at(0).isPlayed() && ok.at(1).isPlayed());
    writeRaw(path, QByteArray("\xEF\xBB\xBF") + kHeader + "\"PC\",\"A\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n");
    CHECK(FileManager::load(path, ok) == 1);                                  // UTF-8 BOM
    writeRaw(path, "\"platform\",\"title\",\"genre\",\"year\",\"rating\",\"comment\",\"bookmarked\",\"played\",\"detail\"\n"
                   "\"PC\",\"A\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n");
    CHECK(FileManager::load(path, ok) == 1);                                  // quoted header
    writeRaw(path, "\"PC\",\"No header\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n");
    CHECK(FileManager::load(path, ok) == 1);                                  // no header at all
}

static void testMissingFilesAndSaveErrors() {
    std::cout << "missing files / save errors\n";
    QTemporaryDir dir;
    GameLibrary lib;
    lib.add(pc("Keep me", "RPG", 2020));
    CHECK(FileManager::load(dir.filePath("nothing.csv"), lib) == 0);          // first run is fine
    CHECK(lib.size() == 1);                                                   // ...and keeps the data
    CHECK(throws<FileException>([&] { GameLibrary t; FileManager::import(dir.filePath("nothing.csv"), t); }));
    CHECK(FileManager::backupCorruptFile(dir.filePath("nothing.csv")).isEmpty());

    writeRaw(dir.filePath("afile.txt"), "x");                                 // a FILE where a folder is needed
    CHECK(throws<FileException>([&] { FileManager::save(dir.filePath("afile.txt/games.csv"), lib); }));

    writeRaw(dir.filePath("bad.csv"), "garbage");
    const QString backup = FileManager::backupCorruptFile(dir.filePath("bad.csv"));
    CHECK(!backup.isEmpty() && QFile::exists(backup) && readRaw(backup) == "garbage");
}

static void testRestartCycles() {
    std::cout << "application restarts (save -> load cycles)\n";
    QTemporaryDir dir;
    const QString a = dir.filePath("a.csv");
    const QString b = dir.filePath("b.csv");

    GameLibrary lib;
    GameInfo i1 = makeInfo(QString::fromUtf8("\u0130stanbul, \"quoted\""), 1958, 10,
                           "line1\nline2, with comma, \"quotes\" and \\ backslash " + QString(300, 'x'));
    i1.genre = "Action, RPG"; i1.bookmarked = true; i1.played = true;
    lib.add(makeGame("PC", i1, "Epic Games"));
    lib.add(makeGame("Console", makeInfo("Edge", 2100, 0, QString(500, 'c')), "Xbox Series X"));
    lib.add(pc("Plain", "Puzzle", 2010, 5, true));

    FileManager::save(a, lib);
    GameLibrary r1;
    CHECK(FileManager::load(a, r1) == 3);                       // "restart" number 1
    CHECK(r1.at(0).title() == i1.title && r1.at(0).genre() == "Action, RPG");
    CHECK(r1.at(0).comment() == i1.comment);
    CHECK(r1.at(0).releaseYear() == 1958 && r1.at(0).rating() == 10);
    CHECK(r1.at(0).isBookmarked() && r1.at(0).isPlayed());
    CHECK(r1.at(0).platformDetail() == "Epic Games");
    CHECK(r1.at(1).releaseYear() == 2100 && r1.at(1).comment().size() == 500);
    CHECK(r1.at(1).platformDetail() == "Xbox Series X");

    FileManager::save(b, r1);                                    // restart number 2
    CHECK(readRaw(a) == readRaw(b));                             // saving what was loaded changes nothing
    GameLibrary r2;
    FileManager::load(b, r2);
    FileManager::save(a, r2);                                    // restart number 3
    CHECK(readRaw(a) == readRaw(b));

    GameLibrary smaller;
    smaller.add(pc("Only one", "RPG", 2020));
    FileManager::save(a, smaller);                               // saving replaces the old content completely
    GameLibrary r3;
    CHECK(FileManager::load(a, r3) == 1 && r3.at(0).title() == "Only one");

    GameLibrary empty;
    FileManager::save(a, empty);                                 // an empty library is saved and loaded too
    GameLibrary r4;
    r4.add(pc("Will be replaced", "RPG", 2020));
    CHECK(FileManager::load(a, r4) == 0 && r4.empty());
}

static void testImport() {
    std::cout << "CSV import\n";
    QTemporaryDir dir;
    const QString path = dir.filePath("import.csv");

    GameLibrary lib;
    lib.add(pc("Hades", "Roguelike", 2020, 9));

    writeRaw(path, kHeader +
        "\"PC\",\"Hades\",\"Roguelike\",\"2020\",\"1\",\"duplicate\",\"0\",\"0\",\"Steam\"\n"
        "\"Console\",\"Hades\",\"Roguelike\",\"2020\",\"8\",\"same title, other platform\",\"0\",\"1\",\"Switch\"\n"
        "\"PC\",\"Celeste\",\"Platformer\",\"2018\",\"9\",\"\",\"1\",\"0\",\"Steam\"\n");
    ImportResult r = FileManager::import(path, lib);
    CHECK(r.added == 2 && r.skippedDuplicates == 1);
    CHECK(lib.size() == 3);
    CHECK(lib.at(0).rating() == 9);                              // existing game was not overwritten

    r = FileManager::import(path, lib);                          // importing the same file again
    CHECK(r.added == 0 && r.skippedDuplicates == 3 && lib.size() == 3);

    GameLibrary empty;                                           // import into an empty library
    CHECK(FileManager::import(path, empty).added == 3);

    writeRaw(path, kHeader +
        "\"PC\",\"Good new game\",\"RPG\",\"2020\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n"
        "\"PC\",\"Broken\",\"RPG\",\"notayear\",\"5\",\"\",\"0\",\"0\",\"Steam\"\n");
    const std::size_t before = lib.size();
    CHECK(throws<FileException>([&] { FileManager::import(path, lib); }));
    CHECK(lib.size() == before);                                 // one bad line -> nothing imported at all
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    testPolymorphism();
    testValidation();
    testDuplicatesAndRemove();
    testSearchFilterSort();
    testStatistics();
    testFiles();
    testCppStandard();
    testBoundaryValues();
    testLibraryBoundaries();
    testCorruptedFiles();
    testMissingFilesAndSaveErrors();
    testRestartCycles();
    testImport();
    std::cout << (g_total - g_failed) << "/" << g_total << " checks passed\n";
    return g_failed == 0 ? 0 : 1;
}
