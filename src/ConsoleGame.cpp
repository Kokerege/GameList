#include "ConsoleGame.h"

ConsoleGame::ConsoleGame(GameInfo info, QString console)
    : Game(std::move(info)), console_(std::move(console)) {}
