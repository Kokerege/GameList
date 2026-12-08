// GUI tests (Qt Test). They drive the real MainWindow and EditGameDialog: typing, clicking buttons,
// selecting table rows. Every test uses its own temporary data file, so your real games are never touched.
#include <functional>
#include <vector>
#include <QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include "EditGameDialog.h"
#include "FileManager.h"
#include "GameFactory.h"
#include "MainWindow.h"

namespace {

// ---- helpers that deal with modal windows (they would block the test otherwise) ----

// Clicks a button of the next QMessageBox that appears, and remembers what it said.
class ModalCloser {
public:
    explicit ModalCloser(QMessageBox::StandardButton button = QMessageBox::Ok) : button_(button) {
        QObject::connect(&timer_, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            seen = true;
            text = box->text();
            if (auto* b = box->button(button_)) b->click(); else box->accept();
        });
        timer_.start(20);
    }
    bool seen = false;
    QString text;
private:
    QMessageBox::StandardButton button_;
    QTimer timer_;
};

using DialogAction = std::function<void(EditGameDialog*)>;

// Runs one action each time the Add/Edit dialog is open. If actions are left over or the last
// action did not close the dialog, the dialog is cancelled so the test can never hang.
class DialogDriver {
public:
    explicit DialogDriver(std::vector<DialogAction> actions) : actions_(std::move(actions)) {
        QObject::connect(&timer_, &QTimer::timeout, [this] {
            if (busy_) return;
            auto* dialog = qobject_cast<EditGameDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            busy_ = true;
            if (next_ < actions_.size()) { ++opened; actions_[next_++](dialog); }
            else dialog->reject();
            busy_ = false;
        });
        timer_.start(20);
    }
    int opened = 0;
    bool allActionsRun() const { return next_ == actions_.size(); }
private:
    std::vector<DialogAction> actions_;
    std::size_t next_ = 0;
    bool busy_ = false;
    QTimer timer_;
};

void fill(EditGameDialog* d, const QString& platform, const QString& title, const QString& genre,
          int year, int rating = 0, bool played = false, bool bookmarked = false,
          const QString& comment = {}, const QString& detail = {}) {
    d->findChild<QComboBox*>("platformCombo")->setCurrentText(platform);
    d->findChild<QLineEdit*>("detailEdit")->setText(detail);
    d->findChild<QLineEdit*>("titleEdit")->setText(title);
    d->findChild<QLineEdit*>("genreEdit")->setText(genre);
    d->findChild<QSpinBox*>("yearSpin")->setValue(year);
    d->findChild<QSpinBox*>("ratingSpin")->setValue(rating);
    d->findChild<QCheckBox*>("playedCheck")->setChecked(played);
    d->findChild<QCheckBox*>("bookmarkedCheck")->setChecked(bookmarked);
    d->findChild<QPlainTextEdit*>("commentEdit")->setPlainText(comment);
}
void clickSave(EditGameDialog* d)   { d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Save)->click(); }
void clickCancel(EditGameDialog* d) { d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click(); }

// ---- helpers for the main window ----

template <typename T> T* find(MainWindow& w, const char* name) {
    T* child = w.findChild<T*>(name);
    Q_ASSERT_X(child, "find", name);
    return child;
}
void click(MainWindow& w, const char* buttonName) { QTest::mouseClick(find<QPushButton>(w, buttonName), Qt::LeftButton); }
void showTab(MainWindow& w, const char* tableName) { find<QTabWidget>(w, "tabs")->setCurrentWidget(find<QTableWidget>(w, tableName)); }

int rowOf(QTableWidget* table, int titleColumn, const QString& title) {
    for (int r = 0; r < table->rowCount(); ++r)
        if (table->item(r, titleColumn)->text() == title) return r;
    return -1;
}
QString cell(QTableWidget* table, int row, int column) { return table->item(row, column)->text(); }

// Hades (PC, played, rated 9), Zelda (Console, played, rated 10), Elden Ring (PC, bookmarked, unplayed)
void seedThreeGames(const QString& path) {
    GameLibrary lib;
    GameInfo a; a.title = "Hades"; a.genre = "Roguelike"; a.releaseYear = 2020; a.rating = 9; a.played = true; a.comment = "great combat";
    GameInfo b; b.title = "Zelda: BOTW"; b.genre = "Adventure"; b.releaseYear = 2017; b.rating = 10; b.played = true;
    GameInfo c; c.title = "Elden Ring"; c.genre = "RPG"; c.releaseYear = 2022; c.bookmarked = true;
    lib.add(makeGame("PC", a, "Steam"));
    lib.add(makeGame("Console", b, "Switch"));
    lib.add(makeGame("PC", c, "Steam"));
    FileManager::save(path, lib);
}
void writeText(const QString& path, const QByteArray& data) { QFile f(path); f.open(QIODevice::WriteOnly); f.write(data); }

}  // namespace

class GuiTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName("GameListTests");
        QCoreApplication::setApplicationName("GameListTests");
        QSettings::setDefaultFormat(QSettings::IniFormat);                 // keep settings out of the registry
        static QTemporaryDir settingsDir;
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    }

    // ---------- start-up ----------
    void startsEmptyWhenThereIsNoFile() {
        QTemporaryDir dir;
        MainWindow w(dir.filePath("games.csv"));
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 0);
        QCOMPARE(find<QTableWidget>(w, "libraryTable")->rowCount(), 0);
        QCOMPARE(find<QTableWidget>(w, "bookmarksTable")->rowCount(), 0);
        QVERIFY(find<QLabel>(w, "summaryLabel")->text().startsWith("0 games"));
    }

    void showsSavedGamesOnStart() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 3);
        QVERIFY(find<QLabel>(w, "summaryLabel")->text().startsWith("3 games"));
    }

    void corruptedDataFileIsBackedUpAndAppStillStarts() {
        QTemporaryDir dir;
        const QString path = dir.filePath("games.csv");
        writeText(path, "platform,title\nthis is garbage\n");
        ModalCloser closer;                                                 // the app warns the user
        MainWindow w(path);
        QVERIFY(closer.seen);
        QVERIFY(closer.text.contains("Line"));
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 0);
        const QStringList backups = QDir(dir.path()).entryList({"games.csv.corrupt-*"});
        QCOMPARE(backups.size(), 1);                                        // the bad file was kept
        QFile backup(dir.filePath(backups.first()));
        QVERIFY(backup.open(QIODevice::ReadOnly));
        QVERIFY(backup.readAll().contains("garbage"));
        // the app is still usable: add a game and it is saved over the damaged file
        DialogDriver driver({[](EditGameDialog* d) { fill(d, "PC", "After repair", "RPG", 2020); clickSave(d); }});
        click(w, "addButton");
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 1);
        GameLibrary reloaded;
        QCOMPARE(FileManager::load(path, reloaded), 1);
    }

    // ---------- add / edit / remove ----------
    void addGameThroughDialog() {
        QTemporaryDir dir;
        const QString path = dir.filePath("games.csv");
        MainWindow w(path);
        DialogDriver driver({[](EditGameDialog* d) {
            fill(d, "Console", "Celeste", "Platformer", 2018, 9, true, false, "Tough but fair", "Switch");
            clickSave(d);
        }});
        click(w, "addButton");
        auto* table = find<QTableWidget>(w, "exploreTable");
        QCOMPARE(table->rowCount(), 1);
        QCOMPARE(cell(table, 0, 1), QString("Celeste"));
        QCOMPARE(cell(table, 0, 4), QString("Console - Switch"));
        QCOMPARE(cell(table, 0, 5), QString("9 / 10"));
        QCOMPARE(find<QTableWidget>(w, "libraryTable")->rowCount(), 1);     // played -> shows in My Library
        QVERIFY(QFile::exists(path));                                       // saved immediately
    }

    void emptyTitleIsRejectedAndDialogStaysOpen() {
        QTemporaryDir dir;
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        DialogDriver driver({
            [](EditGameDialog* d) { fill(d, "PC", "", "RPG", 2020); clickSave(d); },   // invalid -> message box
            [](EditGameDialog* d) { clickCancel(d); },                                  // dialog was still open
        });
        click(w, "addButton");
        QVERIFY(closer.seen);
        QVERIFY(closer.text.contains("Title"));
        QVERIFY(driver.allActionsRun());
        QCOMPARE(w.gameCount(), std::size_t(0));
    }

    void tooLongCommentIsRejected() {
        QTemporaryDir dir;
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        DialogDriver driver({
            [](EditGameDialog* d) { fill(d, "PC", "Long comment", "RPG", 2020, 0, false, false, QString(501, 'x')); clickSave(d); },
            [](EditGameDialog* d) { clickCancel(d); },
        });
        click(w, "addButton");
        QVERIFY(closer.seen);
        QVERIFY(closer.text.contains("Comment"));
        QCOMPARE(w.gameCount(), std::size_t(0));
    }

    void dialogFieldsEnforceTheirLimits() {
        QTemporaryDir dir;
        MainWindow w(dir.filePath("games.csv"));
        bool checked = false;
        DialogDriver driver({[&checked](EditGameDialog* d) {
            auto* year = d->findChild<QSpinBox*>("yearSpin");
            auto* rating = d->findChild<QSpinBox*>("ratingSpin");
            auto* title = d->findChild<QLineEdit*>("titleEdit");
            year->setValue(1800);   QCOMPARE(year->value(), 1958);          // clamps to the minimum
            year->setValue(3000);   QCOMPARE(year->value(), 2100);          // clamps to the maximum
            rating->setValue(11);   QCOMPARE(rating->value(), 10);
            rating->setValue(-5);   QCOMPARE(rating->value(), 0);
            title->setText(QString(150, 'a'));
            QCOMPARE(title->text().size(), 100);                            // typing stops at 100 characters
            checked = true;
            clickCancel(d);
        }});
        click(w, "addButton");
        QVERIFY(checked);
    }

    void duplicateGameIsRejected() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        DialogDriver driver({[](EditGameDialog* d) { fill(d, "PC", "hades", "Roguelike", 2020); clickSave(d); }});
        click(w, "addButton");
        QVERIFY(closer.seen);
        QVERIFY(closer.text.contains("already in your library"));
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 3);
    }

    void sameTitleOnAnotherPlatformIsAllowed() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        DialogDriver driver({[](EditGameDialog* d) { fill(d, "Console", "Hades", "Roguelike", 2020, 0, false, false, {}, "Switch"); clickSave(d); }});
        click(w, "addButton");
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 4);
    }

    void editUpdatesRatingCommentAndPlayed() {
        QTemporaryDir dir;
        const QString path = dir.filePath("games.csv");
        seedThreeGames(path);
        MainWindow w(path);
        auto* explore = find<QTableWidget>(w, "exploreTable");
        explore->setCurrentCell(rowOf(explore, 1, "Elden Ring"), 0);
        DialogDriver driver({[](EditGameDialog* d) {
            QCOMPARE(d->findChild<QLineEdit*>("titleEdit")->text(), QString("Elden Ring"));   // dialog shows current values
            d->findChild<QSpinBox*>("ratingSpin")->setValue(8);
            d->findChild<QCheckBox*>("playedCheck")->setChecked(true);
            d->findChild<QPlainTextEdit*>("commentEdit")->setPlainText("Great boss fights");
            clickSave(d);
        }});
        click(w, "editButton");
        QCOMPARE(find<QTableWidget>(w, "libraryTable")->rowCount(), 3);     // now played as well
        GameLibrary reloaded;
        FileManager::load(path, reloaded);
        bool found = false;
        for (const auto& g : reloaded.games())
            if (g->title() == "Elden Ring") { found = true; QCOMPARE(g->rating(), 8); QCOMPARE(g->comment(), QString("Great boss fights")); }
        QVERIFY(found);
    }

    void editWithoutSelectionShowsAMessage() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        DialogDriver driver({});
        click(w, "editButton");
        QVERIFY(closer.seen);
        QCOMPARE(driver.opened, 0);                                         // no dialog was opened
    }

    void removeAsksForConfirmation() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        auto* explore = find<QTableWidget>(w, "exploreTable");
        explore->setCurrentCell(rowOf(explore, 1, "Hades"), 0);
        {
            ModalCloser no(QMessageBox::No);
            click(w, "removeButton");
            QVERIFY(no.seen);
            QCOMPARE(explore->rowCount(), 3);                               // answering "No" keeps the game
        }
        explore->setCurrentCell(rowOf(explore, 1, "Hades"), 0);
        {
            ModalCloser yes(QMessageBox::Yes);
            click(w, "removeButton");
            QVERIFY(yes.seen);
            QCOMPARE(explore->rowCount(), 2);
            QCOMPARE(rowOf(explore, 1, "Hades"), -1);
        }
    }

    // ---------- search / filter / sort ----------
    void searchFiltersTheTable() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        auto* explore = find<QTableWidget>(w, "exploreTable");
        auto* search = find<QLineEdit>(w, "searchEdit");
        QTest::keyClicks(search, "HAD");                                    // typing, like a user; case-insensitive
        QCOMPARE(explore->rowCount(), 1);
        QCOMPARE(cell(explore, 0, 1), QString("Hades"));
        search->clear();
        QCOMPARE(explore->rowCount(), 3);
        QTest::keyClicks(search, "combat");                                 // matches the comment
        QCOMPARE(explore->rowCount(), 1);
        search->setText("zzzz");
        QCOMPARE(explore->rowCount(), 0);                                   // no match -> empty table, no crash
    }

    void genreFilterAndSort() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        auto* explore = find<QTableWidget>(w, "exploreTable");
        auto* genre = find<QComboBox>(w, "genreCombo");
        auto* sort = find<QComboBox>(w, "sortCombo");

        genre->setCurrentIndex(genre->findData("RPG"));
        QCOMPARE(explore->rowCount(), 1);
        QCOMPARE(cell(explore, 0, 1), QString("Elden Ring"));
        genre->setCurrentIndex(0);                                          // All genres
        QCOMPARE(explore->rowCount(), 3);

        sort->setCurrentIndex(0);   QCOMPARE(cell(explore, 0, 1), QString("Elden Ring"));     // Title A-Z
        sort->setCurrentIndex(1);   QCOMPARE(cell(explore, 0, 1), QString("Zelda: BOTW"));    // Title Z-A
        sort->setCurrentIndex(2);   QCOMPARE(cell(explore, 0, 1), QString("Elden Ring"));     // newest first (2022)
        sort->setCurrentIndex(3);   QCOMPARE(cell(explore, 0, 1), QString("Zelda: BOTW"));    // oldest first (2017)
        sort->setCurrentIndex(4);   QCOMPARE(cell(explore, 0, 1), QString("Zelda: BOTW"));    // rating high-low (10)
    }

    // ---------- tabs ----------
    void myLibraryShowsOnlyPlayedGames() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        auto* library = find<QTableWidget>(w, "libraryTable");
        QCOMPARE(library->rowCount(), 2);
        QCOMPARE(rowOf(library, 0, "Elden Ring"), -1);
    }

    void bookmarksTabShowsOnlyBookmarkedGames() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        auto* bookmarks = find<QTableWidget>(w, "bookmarksTable");
        QCOMPARE(bookmarks->rowCount(), 1);
        QCOMPARE(cell(bookmarks, 0, 0), QString("Elden Ring"));
        QCOMPARE(cell(bookmarks, 0, 3), QString("PC - Steam"));
    }

    void toggleBookmarkMovesGamesInAndOutOfTheBookmarksTab() {
        QTemporaryDir dir;
        const QString path = dir.filePath("games.csv");
        seedThreeGames(path);
        MainWindow w(path);
        auto* explore = find<QTableWidget>(w, "exploreTable");
        auto* bookmarks = find<QTableWidget>(w, "bookmarksTable");

        explore->setCurrentCell(rowOf(explore, 1, "Hades"), 0);             // bookmark Hades from Explore
        click(w, "bookmarkButton");
        QCOMPARE(bookmarks->rowCount(), 2);
        QCOMPARE(cell(explore, rowOf(explore, 1, "Hades"), 0), QString::fromUtf8("\u2605"));

        showTab(w, "bookmarksTable");                                       // remove a bookmark from the Bookmarks tab
        bookmarks->setCurrentCell(rowOf(bookmarks, 0, "Elden Ring"), 0);
        click(w, "bookmarkButton");
        QCOMPARE(bookmarks->rowCount(), 1);
        QCOMPARE(cell(bookmarks, 0, 0), QString("Hades"));

        GameLibrary reloaded;                                               // and it was saved
        FileManager::load(path, reloaded);
        int bookmarked = 0;
        for (const auto& g : reloaded.games()) bookmarked += g->isBookmarked() ? 1 : 0;
        QCOMPARE(bookmarked, 1);
    }

    void searchAlsoFiltersTheBookmarksTab() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        find<QLineEdit>(w, "searchEdit")->setText("zelda");
        QCOMPARE(find<QTableWidget>(w, "bookmarksTable")->rowCount(), 0);
    }

    void statisticsTabShowsNumbers() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        MainWindow w(dir.filePath("games.csv"));
        const QString text = find<QPlainTextEdit>(w, "statsView")->toPlainText();
        QVERIFY(text.contains("Games in library:   3"));
        QVERIFY(text.contains("Average rating:     9.5"));
        QVERIFY(text.contains("Highest rated:      Zelda: BOTW"));
        QVERIFY(text.contains("Lowest rated:       Hades"));
    }

    // ---------- restart ----------
    void dataSurvivesARestart() {
        QTemporaryDir dir;
        const QString path = dir.filePath("games.csv");
        {
            MainWindow first(path);
            DialogDriver driver({[](EditGameDialog* d) {
                fill(d, "PC", "Persistent game", "RPG", 2021, 7, true, true, "Still here, with a comma", "Steam");
                clickSave(d);
            }});
            click(first, "addButton");
            first.close();                                                  // like closing the app
        }
        MainWindow second(path);                                            // like starting it again
        auto* explore = find<QTableWidget>(second, "exploreTable");
        QCOMPARE(explore->rowCount(), 1);
        QCOMPARE(cell(explore, 0, 1), QString("Persistent game"));
        QCOMPARE(find<QTableWidget>(second, "bookmarksTable")->rowCount(), 1);
        QCOMPARE(find<QTableWidget>(second, "libraryTable")->item(0, 4)->text(), QString("Still here, with a comma"));
    }

    // ---------- CSV import / export ----------
    void importAddsNewGamesAndSkipsDuplicates() {
        QTemporaryDir dir;
        const QString path = dir.filePath("games.csv");
        seedThreeGames(path);
        const QString importPath = dir.filePath("friend.csv");
        writeText(importPath,
            "platform,title,genre,year,rating,comment,bookmarked,played,detail\n"
            "PC,Hades,Roguelike,2020,1,duplicate,0,0,Steam\n"
            "PC,Celeste,Platformer,2018,9,,TRUE,FALSE,Steam\n");
        MainWindow w(path);
        ModalCloser closer;
        QVERIFY(w.importFile(importPath));
        QVERIFY(closer.text.contains("Added 1"));
        QVERIFY(closer.text.contains("Skipped 1"));
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 4);
        QCOMPARE(find<QTableWidget>(w, "bookmarksTable")->rowCount(), 2);   // Celeste came in bookmarked
        GameLibrary reloaded;                                               // import is saved automatically
        QCOMPARE(FileManager::load(path, reloaded), 4);
    }

    void importOfACorruptedFileChangesNothing() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        const QString badPath = dir.filePath("bad.csv");
        writeText(badPath,
            "platform,title,genre,year,rating,comment,bookmarked,played,detail\n"
            "PC,Good,RPG,2020,5,,0,0,Steam\n"
            "PC,Bad,RPG,notayear,5,,0,0,Steam\n");
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        QVERIFY(!w.importFile(badPath));
        QVERIFY(closer.seen);
        QVERIFY(closer.text.contains("Line 3"));
        QVERIFY(closer.text.contains("Nothing was changed"));
        QCOMPARE(find<QTableWidget>(w, "exploreTable")->rowCount(), 3);     // not even the good line was added
    }

    void importOfAMissingFileShowsAnError() {
        QTemporaryDir dir;
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        QVERIFY(!w.importFile(dir.filePath("does_not_exist.csv")));
        QVERIFY(closer.seen);
        QVERIFY(closer.text.contains("not found"));
    }

    void importOfABinaryFileIsRejected() {
        QTemporaryDir dir;
        MainWindow w(dir.filePath("games.csv"));
        writeText(dir.filePath("junk.csv"), QByteArray("\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\xff\xfe", 18));
        ModalCloser closer;
        QVERIFY(!w.importFile(dir.filePath("junk.csv")));
        QVERIFY(closer.seen);
        QCOMPARE(w.gameCount(), std::size_t(0));
    }

    void exportThenImportRestoresTheGames() {
        QTemporaryDir dir;
        seedThreeGames(dir.filePath("games.csv"));
        const QString exported = dir.filePath("export.csv");
        {
            MainWindow w(dir.filePath("games.csv"));
            QVERIFY(w.exportFile(exported));
            QVERIFY(QFile::exists(exported));
        }
        MainWindow fresh(dir.filePath("other/games.csv"));                  // a different, empty library
        QCOMPARE(fresh.gameCount(), std::size_t(0));
        ModalCloser closer;
        QVERIFY(fresh.importFile(exported));
        QVERIFY(closer.text.contains("Added 3"));
        QCOMPARE(find<QTableWidget>(fresh, "exploreTable")->rowCount(), 3);
        QCOMPARE(find<QTableWidget>(fresh, "libraryTable")->rowCount(), 2);
        QCOMPARE(find<QTableWidget>(fresh, "bookmarksTable")->rowCount(), 1);
    }

    void exportToAnInvalidPathShowsAnError() {
        QTemporaryDir dir;
        writeText(dir.filePath("afile.txt"), "x");
        MainWindow w(dir.filePath("games.csv"));
        ModalCloser closer;
        QVERIFY(!w.exportFile(dir.filePath("afile.txt/export.csv")));       // a file is in the way of the folder
        QVERIFY(closer.seen);
    }
};

QTEST_MAIN(GuiTests)
#include "test_gui.moc"
