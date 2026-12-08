#pragma once
#include <vector>
#include <QMainWindow>
#include "GameLibrary.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTabWidget;
class QTableWidget;

// Main window: profile + search/filter bar and four tabs:
// Explore (all games), My Library (played games), Bookmarks (want to play), Statistics.
// File menu: import / export a CSV file chosen by the user.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    // dataPath = file used for automatic saving. Empty = the app's data folder (normal use);
    // tests pass a temporary file.
    explicit MainWindow(const QString& dataPath = QString(), QWidget* parent = nullptr);

    bool importFile(const QString& path);   // adds the games of a CSV file (shows messages)
    bool exportFile(const QString& path);   // writes the whole library to a CSV file
    std::size_t gameCount() const { return library_.size(); }

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void refresh();          // re-run the query and refill the tables
    void onAdd();
    void onEdit();
    void onRemove();
    void onToggleBookmark();
    void onProfileEdited();
    void onImport();         // asks for a file, then importFile()
    void onExport();         // asks for a file, then exportFile()

private:
    void buildUi();
    void loadData();
    bool saveData();
    LibraryQuery currentQuery() const;
    QTableWidget* currentTable() const;
    const Game* selectedGame() const;
    void fillExplore(const std::vector<const Game*>& games);
    void fillLibrary(const std::vector<const Game*>& games);
    void fillBookmarks(const std::vector<const Game*>& games);
    void updateGenreCombo();

    GameLibrary library_;
    QString dataPath_;

    QLineEdit* profileEdit_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QComboBox* genreCombo_ = nullptr;
    QComboBox* sortCombo_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QTableWidget* exploreTable_ = nullptr;
    QTableWidget* libraryTable_ = nullptr;
    QTableWidget* bookmarksTable_ = nullptr;
    QPlainTextEdit* statsView_ = nullptr;
    QLabel* summaryLabel_ = nullptr;
};
