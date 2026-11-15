#include "PCGame.h"

PCGame::PCGame(GameInfo info, QString launcher)
    : Game(std::move(info)), launcher_(std::move(launcher)) {}
