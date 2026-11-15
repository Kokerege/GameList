#pragma once
#include <map>
#include <QString>
#include "GameLibrary.h"

struct StatsResult {
    int total = 0;
    int played = 0;
    int bookmarked = 0;
    int rated = 0;
    double averageRating = 0.0;
    const Game* highest = nullptr;   // highest rated game (nullptr if none rated)
    const Game* lowest  = nullptr;   // lowest rated game
    std::map<QString, int> genreCounts;
};

class Statistics {
public:
    static StatsResult compute(const GameLibrary& library);
    static QString report(const GameLibrary& library);   // text shown in the Statistics tab
};
