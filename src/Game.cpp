#include "Game.h"

Game::Game(GameInfo info) : info_(std::move(info)) {}

bool Game::operator==(const Game& other) const {
    return info_.title.trimmed().compare(other.info_.title.trimmed(), Qt::CaseInsensitive) == 0
        && platform() == other.platform();
}

bool Game::operator<(const Game& other) const {
    return info_.title.compare(other.info_.title, Qt::CaseInsensitive) < 0;
}

std::ostream& operator<<(std::ostream& os, const Game& game) {
    os << game.info_.title.toStdString() << " (" << game.info_.releaseYear << ") ["
       << game.info_.genre.toStdString() << "] on " << game.platform().toStdString()
       << " / " << game.platformDetail().toStdString() << " - ";
    if (game.info_.rating > 0) os << game.info_.rating << "/10";
    else                       os << "unrated";
    if (game.info_.bookmarked) os << " *bookmarked*";
    return os;
}
