#pragma once
#include <ostream>
#include <QString>

// Plain data shared by every kind of game (keeps constructors short).
struct GameInfo {
    QString title;
    QString genre;
    int     releaseYear = 0;
    int     rating      = 0;      // 0 = not rated, otherwise 1..10
    QString comment;
    bool    bookmarked  = false;  // "want to play" bookmark
    bool    played      = false;  // finished / played
};

// Abstract base class. A game always belongs to a platform family, so
// platform() and platformDetail() are pure virtual and implemented by
// PCGame and ConsoleGame.
class Game {
public:
    explicit Game(GameInfo info);
    virtual ~Game() = default;

    // ---- pure virtual functions ----
    virtual QString platform() const = 0;        // "PC" or "Console"
    virtual QString platformDetail() const = 0;  // launcher / console name

    // ---- accessors ----
    const QString& title() const        { return info_.title; }
    const QString& genre() const        { return info_.genre; }
    int  releaseYear() const            { return info_.releaseYear; }
    int  rating() const                 { return info_.rating; }
    const QString& comment() const      { return info_.comment; }
    bool isBookmarked() const           { return info_.bookmarked; }
    bool isPlayed() const               { return info_.played; }
    const GameInfo& info() const        { return info_; }

    void setBookmarked(bool value)      { info_.bookmarked = value; }
    void setPlayed(bool value)          { info_.played = value; }
    void setRating(int value)           { info_.rating = value; }
    void setComment(const QString& c)   { info_.comment = c; }

    // ---- operator overloading ----
    bool operator==(const Game& other) const;  // same title (case-insensitive) + platform
    bool operator!=(const Game& other) const { return !(*this == other); }
    bool operator<(const Game& other) const;   // alphabetical by title

    // Friend function: prints a game using its private data.
    friend std::ostream& operator<<(std::ostream& os, const Game& game);

private:
    GameInfo info_;
};
