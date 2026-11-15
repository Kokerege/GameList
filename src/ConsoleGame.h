#pragma once
#include "Game.h"

class ConsoleGame : public Game {
public:
    ConsoleGame(GameInfo info, QString console = "PlayStation 5");
    QString platform() const override       { return "Console"; }
    QString platformDetail() const override { return console_; }
    const QString& console() const          { return console_; }
private:
    QString console_;  // PlayStation 5, Xbox Series X, Switch...
};
