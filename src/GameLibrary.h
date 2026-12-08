#pragma once
#include <cstddef>
#include <memory>
#include <vector>
#include <QString>
#include <QStringList>
#include "Game.h"

enum class SortKey { Title, Year, Rating };

// Everything the UI can ask for when it searches / filters / sorts.
struct LibraryQuery {
    QString text;                    // matches title, genre or comment
    QString genre;                   // empty = all genres
    SortKey sortKey   = SortKey::Title;
    bool    ascending = true;
    bool    playedOnly = false;
    bool    bookmarkedOnly = false;
};

// Owns every game. Games are stored as base-class smart pointers, so the
// same container holds PCGame and ConsoleGame objects (polymorphism).
class GameLibrary {
public:
    void add(std::unique_ptr<Game> game);                       // validates + rejects duplicates
    void replace(std::size_t index, std::unique_ptr<Game> game);
    void removeAt(std::size_t index);
    void clear() { games_.clear(); }
    std::vector<std::unique_ptr<Game>> takeAll();               // empties the library and hands the games over

    std::size_t size() const  { return games_.size(); }
    bool empty() const        { return games_.empty(); }
    const Game& at(std::size_t index) const;
    Game& at(std::size_t index);
    int indexOf(const Game* game) const;                        // -1 if not found
    const std::vector<std::unique_ptr<Game>>& games() const { return games_; }

    std::vector<const Game*> search(const QString& text) const;
    std::vector<const Game*> filterByGenre(const QString& genre) const;
    std::vector<const Game*> query(const LibraryQuery& q) const;
    QStringList genres() const;                                 // sorted, unique

    // Template: returns every game for which pred(const Game&) is true.
    template <typename Predicate>
    std::vector<const Game*> filterIf(Predicate pred) const {
        std::vector<const Game*> result;
        for (const auto& game : games_)
            if (pred(*game)) result.push_back(game.get());
        return result;
    }

private:
    bool hasDuplicate(const Game& game, int ignoreIndex = -1) const;
    std::vector<std::unique_ptr<Game>> games_;
};
