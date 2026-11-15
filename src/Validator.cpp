#include "Validator.h"
#include "GameException.h"

void Validator::validateInfo(const GameInfo& info) {
    if (info.title.trimmed().isEmpty())
        throw ValidationException("Title cannot be empty.");
    if (info.title.trimmed().size() > MaxTitleLength)
        throw ValidationException(QString("Title is too long (max %1 characters).").arg(MaxTitleLength));
    if (info.genre.trimmed().isEmpty())
        throw ValidationException("Genre cannot be empty.");
    if (info.releaseYear < MinYear || info.releaseYear > MaxYear)
        throw ValidationException(QString("Release year must be between %1 and %2.").arg(MinYear).arg(MaxYear));
    if (info.rating < 0 || info.rating > MaxRating)
        throw ValidationException(QString("Rating must be between 0 and %1 (0 = not rated).").arg(MaxRating));
    if (info.comment.size() > MaxCommentLength)
        throw ValidationException(QString("Comment is too long (max %1 characters).").arg(MaxCommentLength));
}

void Validator::validate(const Game& game) {
    validateInfo(game.info());
    if (game.platformDetail().trimmed().isEmpty())
        throw ValidationException("Launcher / console name cannot be empty.");
}
