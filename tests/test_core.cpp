// Console tests for the non-GUI part of Game List.
#include <iostream>
#include <sstream>
#include <QCoreApplication>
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

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    testPolymorphism();
    testValidation();
    testDuplicatesAndRemove();
    testSearchFilterSort();
    testStatistics();
    testFiles();
    std::cout << (g_total - g_failed) << "/" << g_total << " checks passed\n";
    return g_failed == 0 ? 0 : 1;
}
