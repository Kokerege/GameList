#include "GameLibrary.h"
#include <algorithm>
#include <set>
#include "GameException.h"
#include "Validator.h"

bool GameLibrary::hasDuplicate(const Game& game, int ignoreIndex) const {
    for (std::size_t i = 0; i < games_.size(); ++i) {
        if (static_cast<int>(i) == ignoreIndex) continue;
        if (*games_[i] == game) return true;   // uses operator==
    }
    return false;
}

void GameLibrary::add(std::unique_ptr<Game> game) {
    if (!game) throw ValidationException("No game to add.");
    Validator::validate(*game);
    if (hasDuplicate(*game))
        throw DuplicateGameException(QString("\"%1\" is already in your library for %2.")
                                         .arg(game->title(), game->platform()));
    games_.push_back(std::move(game));
}

void GameLibrary::replace(std::size_t index, std::unique_ptr<Game> game) {
    if (index >= games_.size()) throw NotFoundException("That game no longer exists.");
    if (!game) throw ValidationException("No game to save.");
    Validator::validate(*game);
    if (hasDuplicate(*game, static_cast<int>(index)))
        throw DuplicateGameException(QString("\"%1\" is already in your library for %2.")
                                         .arg(game->title(), game->platform()));
    games_[index] = std::move(game);
}

void GameLibrary::removeAt(std::size_t index) {
    if (index >= games_.size()) throw NotFoundException("That game no longer exists.");
    games_.erase(games_.begin() + static_cast<std::ptrdiff_t>(index));
}

std::vector<std::unique_ptr<Game>> GameLibrary::takeAll() {
    std::vector<std::unique_ptr<Game>> taken = std::move(games_);
    games_.clear();
    return taken;
}

const Game& GameLibrary::at(std::size_t index) const {
    if (index >= games_.size()) throw NotFoundException("Game index out of range.");
    return *games_[index];
}

Game& GameLibrary::at(std::size_t index) {
    if (index >= games_.size()) throw NotFoundException("Game index out of range.");
    return *games_[index];
}

int GameLibrary::indexOf(const Game* game) const {
    for (std::size_t i = 0; i < games_.size(); ++i)
        if (games_[i].get() == game) return static_cast<int>(i);
    return -1;
}

std::vector<const Game*> GameLibrary::search(const QString& text) const {
    const QString needle = text.trimmed();
    return filterIf([&](const Game& g) {
        return needle.isEmpty()
            || g.title().contains(needle, Qt::CaseInsensitive)
            || g.genre().contains(needle, Qt::CaseInsensitive)
            || g.comment().contains(needle, Qt::CaseInsensitive);
    });
}

std::vector<const Game*> GameLibrary::filterByGenre(const QString& genre) const {
    return filterIf([&](const Game& g) {
        return genre.isEmpty() || g.genre().compare(genre, Qt::CaseInsensitive) == 0;
    });
}

std::vector<const Game*> GameLibrary::query(const LibraryQuery& q) const {
    const QString needle = q.text.trimmed();
    auto result = filterIf([&](const Game& g) {
        if (q.playedOnly && !g.isPlayed()) return false;
        if (q.bookmarkedOnly && !g.isBookmarked()) return false;
        if (!q.genre.isEmpty() && g.genre().compare(q.genre, Qt::CaseInsensitive) != 0) return false;
        if (needle.isEmpty()) return true;
        return g.title().contains(needle, Qt::CaseInsensitive)
            || g.genre().contains(needle, Qt::CaseInsensitive)
            || g.comment().contains(needle, Qt::CaseInsensitive);
    });

    std::stable_sort(result.begin(), result.end(), [&](const Game* a, const Game* b) {
        int cmp = 0;
        switch (q.sortKey) {
        case SortKey::Title:  cmp = a->title().compare(b->title(), Qt::CaseInsensitive); break;
        case SortKey::Year:   cmp = a->releaseYear() - b->releaseYear(); break;
        case SortKey::Rating: cmp = a->rating() - b->rating(); break;
        }
        return q.ascending ? cmp < 0 : cmp > 0;
    });
    return result;
}

QStringList GameLibrary::genres() const {
    std::set<QString> unique;   // STL set keeps them sorted and unique
    for (const auto& g : games_) unique.insert(g->genre().trimmed());
    QStringList list;
    for (const QString& s : unique) list << s;
    return list;
}
