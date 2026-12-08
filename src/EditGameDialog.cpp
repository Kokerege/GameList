#include "EditGameDialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QVBoxLayout>
#include "GameException.h"
#include "GameFactory.h"
#include "Validator.h"

EditGameDialog::EditGameDialog(QWidget* parent, const Game* existing) : QDialog(parent) {
    setWindowTitle(existing ? "Edit game" : "Add game");
    setMinimumWidth(420);

    platform_ = new QComboBox;
    platform_->addItems({"PC", "Console"});
    title_ = new QLineEdit;
    title_->setMaxLength(Validator::MaxTitleLength);
    genre_ = new QLineEdit;
    genre_->setPlaceholderText("e.g. RPG, Platformer, Roguelike");
    year_ = new QSpinBox;
    year_->setRange(Validator::MinYear, Validator::MaxYear);
    year_->setValue(QDate::currentDate().year());
    rating_ = new QSpinBox;
    rating_->setRange(0, Validator::MaxRating);
    rating_->setSpecialValueText("Not rated");
    detail_ = new QLineEdit;
    detailLabel_ = new QLabel;
    played_ = new QCheckBox("I played / finished this game");
    bookmarked_ = new QCheckBox("Bookmark (want to play)");
    comment_ = new QPlainTextEdit;
    comment_->setPlaceholderText("Which part did you like the most?");
    comment_->setFixedHeight(90);

    platform_->setObjectName("platformCombo");
    title_->setObjectName("titleEdit");
    genre_->setObjectName("genreEdit");
    year_->setObjectName("yearSpin");
    rating_->setObjectName("ratingSpin");
    detail_->setObjectName("detailEdit");
    played_->setObjectName("playedCheck");
    bookmarked_->setObjectName("bookmarkedCheck");
    comment_->setObjectName("commentEdit");

    auto* form = new QFormLayout;
    form->addRow("Platform:", platform_);
    form->addRow(detailLabel_, detail_);
    form->addRow("Title:", title_);
    form->addRow("Genre:", genre_);
    form->addRow("Release year:", year_);
    form->addRow("Rating (0-10):", rating_);
    form->addRow(played_);
    form->addRow(bookmarked_);
    form->addRow("Comment:", comment_);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &EditGameDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(platform_, &QComboBox::currentTextChanged, this, &EditGameDialog::onPlatformChanged);

    if (existing) {
        platform_->setCurrentText(existing->platform());
        detail_->setText(existing->platformDetail());
        title_->setText(existing->title());
        genre_->setText(existing->genre());
        year_->setValue(existing->releaseYear());
        rating_->setValue(existing->rating());
        played_->setChecked(existing->isPlayed());
        bookmarked_->setChecked(existing->isBookmarked());
        comment_->setPlainText(existing->comment());
    }
    onPlatformChanged();
}

void EditGameDialog::onPlatformChanged() {
    const bool isPc = platform_->currentText() == "PC";
    detailLabel_->setText(isPc ? "Launcher:" : "Console:");
    detail_->setPlaceholderText(isPc ? "Steam, Epic, GOG..." : "PlayStation 5, Switch, Xbox...");
}

void EditGameDialog::onAccept() {
    try {
        GameInfo info;
        info.title       = title_->text().trimmed();
        info.genre       = genre_->text().trimmed();
        info.releaseYear = year_->value();
        info.rating      = rating_->value();
        info.comment     = comment_->toPlainText().trimmed();
        info.played      = played_->isChecked();
        info.bookmarked  = bookmarked_->isChecked();
        auto game = makeGame(platform_->currentText(), info, detail_->text());
        Validator::validate(*game);      // show problems here, before closing the dialog
        built_ = std::move(game);
        accept();
    } catch (const GameException& e) {
        QMessageBox::warning(this, "Invalid input", e.message());
    }
}
