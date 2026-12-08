#include "MainWindow.h"
#include <QAction>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include "EditGameDialog.h"
#include "FileManager.h"
#include "GameException.h"
#include "Statistics.h"

namespace {

QTableWidgetItem* makeItem(const QString& text, const Game* game = nullptr,
                           Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    item->setTextAlignment(align);
    if (game)
        item->setData(Qt::UserRole, static_cast<qulonglong>(reinterpret_cast<quintptr>(game)));
    return item;
}

QString ratingText(const Game& g) {
    return g.rating() > 0 ? QString("%1 / 10").arg(g.rating()) : QString("-");
}

QTableWidget* makeTable(const QStringList& headers) {
    auto* table = new QTableWidget(0, headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->setAlternatingRowColors(true);
    table->horizontalHeader()->setStretchLastSection(true);
    return table;
}

}  // namespace

MainWindow::MainWindow(const QString& dataPath, QWidget* parent)
    : QMainWindow(parent), dataPath_(dataPath) {
    setObjectName("MainWindow");
    setWindowTitle("Game List");
    resize(900, 600);
    buildUi();
    loadData();
    refresh();
}

void MainWindow::buildUi() {
    auto* central = new QWidget;
    auto* root = new QVBoxLayout(central);

    // ---- profile row ----
    auto* profileRow = new QHBoxLayout;
    profileRow->addWidget(new QLabel("Profile:"));
    profileEdit_ = new QLineEdit;
    profileEdit_->setPlaceholderText("Your gamer name");
    profileEdit_->setMaximumWidth(220);
    profileEdit_->setText(QSettings().value("profile/name", "").toString());
    profileRow->addWidget(profileEdit_);
    summaryLabel_ = new QLabel;
    profileRow->addStretch();
    profileRow->addWidget(summaryLabel_);
    root->addLayout(profileRow);

    // ---- search / filter / sort row ----
    auto* filterRow = new QHBoxLayout;
    searchEdit_ = new QLineEdit;
    searchEdit_->setPlaceholderText("Search title, genre or comment...");
    searchEdit_->setClearButtonEnabled(true);
    genreCombo_ = new QComboBox;
    genreCombo_->addItem("All genres", QString());
    sortCombo_ = new QComboBox;
    sortCombo_->addItems({"Title A-Z", "Title Z-A", "Year (newest)", "Year (oldest)",
                          "Rating (high-low)", "Rating (low-high)"});
    filterRow->addWidget(searchEdit_, 1);
    filterRow->addWidget(new QLabel("Genre:"));
    filterRow->addWidget(genreCombo_);
    filterRow->addWidget(new QLabel("Sort:"));
    filterRow->addWidget(sortCombo_);
    root->addLayout(filterRow);

    // ---- tabs ----
    tabs_ = new QTabWidget;
    exploreTable_ = makeTable({"Bookmark", "Title", "Genre", "Year", "Platform", "Rating"});
    exploreTable_->setColumnWidth(0, 80);
    exploreTable_->setColumnWidth(1, 260);
    exploreTable_->setColumnWidth(2, 140);
    exploreTable_->setColumnWidth(3, 60);
    exploreTable_->setColumnWidth(4, 140);
    libraryTable_ = makeTable({"Title", "Genre", "Platform", "Rating", "Comment"});
    libraryTable_->setColumnWidth(0, 240);
    libraryTable_->setColumnWidth(1, 130);
    libraryTable_->setColumnWidth(2, 130);
    libraryTable_->setColumnWidth(3, 70);
    bookmarksTable_ = makeTable({"Title", "Genre", "Year", "Platform"});
    bookmarksTable_->setColumnWidth(0, 300);
    bookmarksTable_->setColumnWidth(1, 160);
    bookmarksTable_->setColumnWidth(2, 70);
    statsView_ = new QPlainTextEdit;
    statsView_->setReadOnly(true);
    QFont mono("Monospace");
    mono.setStyleHint(QFont::TypeWriter);
    statsView_->setFont(mono);

    tabs_->addTab(exploreTable_, "Explore");
    tabs_->addTab(libraryTable_, "My Library");
    tabs_->addTab(bookmarksTable_, "Bookmarks");
    tabs_->addTab(statsView_, "Statistics");
    root->addWidget(tabs_, 1);

    // ---- action buttons ----
    auto* buttonRow = new QHBoxLayout;
    auto* addBtn = new QPushButton("Add game");
    auto* editBtn = new QPushButton("Edit / rate");
    auto* bookmarkBtn = new QPushButton("Toggle bookmark");
    auto* removeBtn = new QPushButton("Remove");
    buttonRow->addWidget(addBtn);
    buttonRow->addWidget(editBtn);
    buttonRow->addWidget(bookmarkBtn);
    buttonRow->addStretch();
    buttonRow->addWidget(removeBtn);
    root->addLayout(buttonRow);

    setCentralWidget(central);

    // ---- File menu: import / export ----
    auto* fileMenu = menuBar()->addMenu("&File");
    auto* importAction = fileMenu->addAction("&Import CSV...");
    importAction->setObjectName("importAction");
    importAction->setShortcut(QKeySequence("Ctrl+I"));
    auto* exportAction = fileMenu->addAction("&Export CSV...");
    exportAction->setObjectName("exportAction");
    exportAction->setShortcut(QKeySequence("Ctrl+E"));
    fileMenu->addSeparator();
    auto* exitAction = fileMenu->addAction("E&xit");
    connect(importAction, &QAction::triggered, this, &MainWindow::onImport);
    connect(exportAction, &QAction::triggered, this, &MainWindow::onExport);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    // ---- object names (used by the GUI tests) ----
    profileEdit_->setObjectName("profileEdit");
    searchEdit_->setObjectName("searchEdit");
    genreCombo_->setObjectName("genreCombo");
    sortCombo_->setObjectName("sortCombo");
    tabs_->setObjectName("tabs");
    exploreTable_->setObjectName("exploreTable");
    libraryTable_->setObjectName("libraryTable");
    bookmarksTable_->setObjectName("bookmarksTable");
    statsView_->setObjectName("statsView");
    summaryLabel_->setObjectName("summaryLabel");
    addBtn->setObjectName("addButton");
    editBtn->setObjectName("editButton");
    bookmarkBtn->setObjectName("bookmarkButton");
    removeBtn->setObjectName("removeButton");

    connect(searchEdit_, &QLineEdit::textChanged, this, &MainWindow::refresh);
    connect(genreCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(sortCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(profileEdit_, &QLineEdit::editingFinished, this, &MainWindow::onProfileEdited);
    connect(tabs_, &QTabWidget::currentChanged, this, [this] { refresh(); });
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEdit);
    connect(bookmarkBtn, &QPushButton::clicked, this, &MainWindow::onToggleBookmark);
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::onRemove);
    connect(exploreTable_, &QTableWidget::cellDoubleClicked, this, [this] { onEdit(); });
    connect(libraryTable_, &QTableWidget::cellDoubleClicked, this, [this] { onEdit(); });
    connect(bookmarksTable_, &QTableWidget::cellDoubleClicked, this, [this] { onEdit(); });
}

void MainWindow::loadData() {
    if (dataPath_.isEmpty()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        dataPath_ = QDir(dir).filePath("games.csv");
    }
    try {
        const int n = FileManager::load(dataPath_, library_);
        statusBar()->showMessage(QString("Loaded %1 game(s) from %2").arg(n).arg(dataPath_), 5000);
    } catch (const GameException& e) {
        // Keep a copy of the damaged file: the next save would overwrite it.
        const QString backup = FileManager::backupCorruptFile(dataPath_);
        library_.clear();
        QString text = e.message() + "\n\n";
        text += backup.isEmpty() ? QString("The damaged file could not be copied.")
                                 : QString("A copy of the damaged file was kept as:\n%1").arg(backup);
        text += "\n\nThe app starts with an empty library.";
        QMessageBox::warning(this, "Could not load your games", text);
    }
}

bool MainWindow::saveData() {
    try {
        FileManager::save(dataPath_, library_);
        return true;
    } catch (const GameException& e) {
        QMessageBox::critical(this, "Could not save", e.message());
        return false;
    }
}

LibraryQuery MainWindow::currentQuery() const {
    LibraryQuery q;
    q.text = searchEdit_->text();
    q.genre = genreCombo_->currentData().toString();
    switch (sortCombo_->currentIndex()) {
    case 0: q.sortKey = SortKey::Title;  q.ascending = true;  break;
    case 1: q.sortKey = SortKey::Title;  q.ascending = false; break;
    case 2: q.sortKey = SortKey::Year;   q.ascending = false; break;
    case 3: q.sortKey = SortKey::Year;   q.ascending = true;  break;
    case 4: q.sortKey = SortKey::Rating; q.ascending = false; break;
    default: q.sortKey = SortKey::Rating; q.ascending = true; break;
    }
    return q;
}

void MainWindow::updateGenreCombo() {
    const QString selected = genreCombo_->currentData().toString();
    QSignalBlocker blocker(genreCombo_);
    genreCombo_->clear();
    genreCombo_->addItem("All genres", QString());
    for (const QString& g : library_.genres()) genreCombo_->addItem(g, g);
    const int idx = genreCombo_->findData(selected);
    genreCombo_->setCurrentIndex(idx >= 0 ? idx : 0);
}

void MainWindow::refresh() {
    updateGenreCombo();

    LibraryQuery q = currentQuery();
    fillExplore(library_.query(q));
    q.playedOnly = true;
    fillLibrary(library_.query(q));
    q.playedOnly = false;
    q.bookmarkedOnly = true;
    fillBookmarks(library_.query(q));

    statsView_->setPlainText(Statistics::report(library_));

    const StatsResult s = Statistics::compute(library_);
    summaryLabel_->setText(QString("%1 games  |  %2 played  |  %3 bookmarked")
                               .arg(s.total).arg(s.played).arg(s.bookmarked));
}

void MainWindow::fillExplore(const std::vector<const Game*>& games) {
    exploreTable_->setRowCount(0);
    exploreTable_->setRowCount(static_cast<int>(games.size()));
    int row = 0;
    for (const Game* g : games) {
        const auto center = Qt::AlignHCenter | Qt::AlignVCenter;
        exploreTable_->setItem(row, 0, makeItem(g->isBookmarked() ? QString::fromUtf8("\u2605") : QString(), g, center));
        exploreTable_->setItem(row, 1, makeItem(g->title()));
        exploreTable_->setItem(row, 2, makeItem(g->genre()));
        exploreTable_->setItem(row, 3, makeItem(QString::number(g->releaseYear()), nullptr, center));
        exploreTable_->setItem(row, 4, makeItem(g->platform() + " - " + g->platformDetail()));
        exploreTable_->setItem(row, 5, makeItem(ratingText(*g), nullptr, center));
        ++row;
    }
}

void MainWindow::fillLibrary(const std::vector<const Game*>& games) {
    libraryTable_->setRowCount(0);
    libraryTable_->setRowCount(static_cast<int>(games.size()));
    int row = 0;
    for (const Game* g : games) {
        const auto center = Qt::AlignHCenter | Qt::AlignVCenter;
        QString comment = g->comment();
        comment.replace('\n', ' ');
        libraryTable_->setItem(row, 0, makeItem(g->title(), g));
        libraryTable_->setItem(row, 1, makeItem(g->genre()));
        libraryTable_->setItem(row, 2, makeItem(g->platform()));
        libraryTable_->setItem(row, 3, makeItem(ratingText(*g), nullptr, center));
        libraryTable_->setItem(row, 4, makeItem(comment));
        ++row;
    }
}

void MainWindow::fillBookmarks(const std::vector<const Game*>& games) {
    bookmarksTable_->setRowCount(0);
    bookmarksTable_->setRowCount(static_cast<int>(games.size()));
    int row = 0;
    for (const Game* g : games) {
        const auto center = Qt::AlignHCenter | Qt::AlignVCenter;
        bookmarksTable_->setItem(row, 0, makeItem(g->title(), g));
        bookmarksTable_->setItem(row, 1, makeItem(g->genre()));
        bookmarksTable_->setItem(row, 2, makeItem(QString::number(g->releaseYear()), nullptr, center));
        bookmarksTable_->setItem(row, 3, makeItem(g->platform() + " - " + g->platformDetail()));
        ++row;
    }
}

QTableWidget* MainWindow::currentTable() const {
    if (tabs_->currentWidget() == exploreTable_) return exploreTable_;
    if (tabs_->currentWidget() == libraryTable_) return libraryTable_;
    if (tabs_->currentWidget() == bookmarksTable_) return bookmarksTable_;
    return nullptr;
}

const Game* MainWindow::selectedGame() const {
    QTableWidget* table = currentTable();
    if (!table || table->currentRow() < 0) return nullptr;
    const QTableWidgetItem* item = table->item(table->currentRow(), 0);
    if (!item) return nullptr;
    return reinterpret_cast<const Game*>(static_cast<quintptr>(item->data(Qt::UserRole).toULongLong()));
}

void MainWindow::onAdd() {
    EditGameDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        library_.add(dialog.takeGame());
    } catch (const GameException& e) {
        QMessageBox::warning(this, "Could not add game", e.message());
        return;
    }
    saveData();
    refresh();
}

void MainWindow::onEdit() {
    const Game* game = selectedGame();
    if (!game) {
        QMessageBox::information(this, "Edit game", "Select a game in the list first.");
        return;
    }
    const int index = library_.indexOf(game);
    if (index < 0) return;
    EditGameDialog dialog(this, game);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        library_.replace(static_cast<std::size_t>(index), dialog.takeGame());
    } catch (const GameException& e) {
        QMessageBox::warning(this, "Could not save changes", e.message());
        return;
    }
    saveData();
    refresh();
}

void MainWindow::onRemove() {
    const Game* game = selectedGame();
    if (!game) {
        QMessageBox::information(this, "Remove game", "Select a game in the list first.");
        return;
    }
    const auto answer = QMessageBox::question(this, "Remove game",
                                              QString("Remove \"%1\" from your library?").arg(game->title()));
    if (answer != QMessageBox::Yes) return;
    try {
        library_.removeAt(static_cast<std::size_t>(library_.indexOf(game)));
    } catch (const GameException& e) {
        QMessageBox::warning(this, "Could not remove game", e.message());
        return;
    }
    saveData();
    refresh();
}

void MainWindow::onToggleBookmark() {
    const Game* game = selectedGame();
    if (!game) {
        QMessageBox::information(this, "Bookmark", "Select a game in the list first.");
        return;
    }
    try {
        Game& editable = library_.at(static_cast<std::size_t>(library_.indexOf(game)));
        editable.setBookmarked(!editable.isBookmarked());
    } catch (const GameException& e) {
        QMessageBox::warning(this, "Bookmark", e.message());
        return;
    }
    saveData();
    refresh();
}

void MainWindow::onProfileEdited() {
    QSettings().setValue("profile/name", profileEdit_->text().trimmed());
}

bool MainWindow::importFile(const QString& path) {
    try {
        const ImportResult r = FileManager::import(path, library_);
        saveData();
        refresh();
        QMessageBox::information(this, "Import finished",
                                 QString("Added %1 game(s).\nSkipped %2 game(s) that were already in your library.")
                                     .arg(r.added).arg(r.skippedDuplicates));
        return true;
    } catch (const GameException& e) {
        QMessageBox::warning(this, "Could not import file", e.message() + "\n\nNothing was changed.");
        return false;
    }
}

bool MainWindow::exportFile(const QString& path) {
    try {
        FileManager::save(path, library_);
        statusBar()->showMessage(QString("Exported %1 game(s) to %2").arg(library_.size()).arg(path), 5000);
        return true;
    } catch (const GameException& e) {
        QMessageBox::critical(this, "Could not export", e.message());
        return false;
    }
}

void MainWindow::onImport() {
    const QString path = QFileDialog::getOpenFileName(this, "Import games from a CSV file", QString(),
                                                      "CSV files (*.csv);;All files (*)");
    if (!path.isEmpty()) importFile(path);
}

void MainWindow::onExport() {
    QString path = QFileDialog::getSaveFileName(this, "Export games to a CSV file", "games_export.csv",
                                                "CSV files (*.csv)");
    if (path.isEmpty()) return;
    if (QFileInfo(path).suffix().isEmpty()) path += ".csv";
    exportFile(path);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveData();
    QMainWindow::closeEvent(event);
}
