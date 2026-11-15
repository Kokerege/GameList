#pragma once
#include "Game.h"

class PCGame : public Game {
public:
    PCGame(GameInfo info, QString launcher = "Steam");
    QString platform() const override       { return "PC"; }
    QString platformDetail() const override { return launcher_; }
    const QString& launcher() const         { return launcher_; }
private:
    QString launcher_;  // Steam, Epic, GOG...
};
