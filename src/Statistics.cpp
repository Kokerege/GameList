#include "Statistics.h"

StatsResult Statistics::compute(const GameLibrary& library) {
    StatsResult r;
    int ratingSum = 0;
    for (const auto& ptr : library.games()) {
        const Game& g = *ptr;
        ++r.total;
        if (g.isPlayed()) ++r.played;
        if (g.isBookmarked()) ++r.bookmarked;
        ++r.genreCounts[g.genre().trimmed()];
        if (g.rating() > 0) {
            ++r.rated;
            ratingSum += g.rating();
            if (!r.highest || g.rating() > r.highest->rating()) r.highest = &g;
            if (!r.lowest  || g.rating() < r.lowest->rating())  r.lowest  = &g;
        }
    }
    if (r.rated > 0) r.averageRating = static_cast<double>(ratingSum) / r.rated;
    return r;
}

QString Statistics::report(const GameLibrary& library) {
    const StatsResult r = compute(library);
    QString text;
    text += QString("Games in library:   %1\n").arg(r.total);
    text += QString("Games played:       %1\n").arg(r.played);
    text += QString("Bookmarked:         %1\n").arg(r.bookmarked);
    text += QString("Rated games:        %1\n").arg(r.rated);
    if (r.rated > 0) {
        text += QString("Average rating:     %1 / 10\n").arg(r.averageRating, 0, 'f', 1);
        text += QString("\nHighest rated:      %1 (%2/10, %3)\n")
                    .arg(r.highest->title()).arg(r.highest->rating()).arg(r.highest->platform());
        text += QString("Lowest rated:       %1 (%2/10, %3)\n")
                    .arg(r.lowest->title()).arg(r.lowest->rating()).arg(r.lowest->platform());
    } else {
        text += "\nRate some games to see your highest and lowest rated.\n";
    }
    if (!r.genreCounts.empty()) {
        text += "\nGames per genre:\n";
        for (const auto& [genre, count] : r.genreCounts)
            text += QString("  %1: %2\n").arg(genre).arg(count);
    }
    return text;
}
