#pragma once
#include "Game.h"

// Input validation. Every check throws ValidationException with a
// message that can be shown directly to the user.
class Validator {
public:
    static constexpr int MinYear = 1958;
    static constexpr int MaxYear = 2100;
    static constexpr int MaxRating = 10;
    static constexpr int MaxTitleLength = 100;
    static constexpr int MaxCommentLength = 500;

    static void validate(const Game& game);
    static void validateInfo(const GameInfo& info);
};
