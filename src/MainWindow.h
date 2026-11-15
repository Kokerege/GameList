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

// Main window: profile + search/filter bar, Explore tab (all games),
// Library tab (played games with ratings), Statistics tab.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void refresh();          // re-run the query and refill the tables
    void onAdd();
    void onEdit();
    void onRemove();
    void onToggleBookmark();
    void onProfileEdited();

private:
    void buildUi();
    void loadData();
    bool saveData();
    LibraryQuery currentQuery() const;
    QTableWidget* currentTable() const;
    const Game* selectedGame() const;
    void fillExplore(const std::vector<const Game*>& games);
    void fillLibrary(const std::vector<const Game*>& games);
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
    QPlainTextEdit* statsView_ = nullptr;
    QLabel* summaryLabel_ = nullptr;
};
