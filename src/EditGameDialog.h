#pragma once
#include <memory>
#include <QDialog>
#include "Game.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

// Add / edit window: platform, title, genre, year, rating, comment, played, bookmark.
class EditGameDialog : public QDialog {
    Q_OBJECT
public:
    explicit EditGameDialog(QWidget* parent = nullptr, const Game* existing = nullptr);
    std::unique_ptr<Game> takeGame() { return std::move(built_); }

private slots:
    void onAccept();
    void onPlatformChanged();

private:
    QComboBox* platform_;
    QLineEdit* title_;
    QLineEdit* genre_;
    QSpinBox* year_;
    QSpinBox* rating_;
    QLineEdit* detail_;
    QLabel* detailLabel_;
    QCheckBox* played_;
    QCheckBox* bookmarked_;
    QPlainTextEdit* comment_;
    std::unique_ptr<Game> built_;
};
