#pragma once
#include <QString>
#include <QStringList>
#include "GameLibrary.h"

struct ImportResult {
    int added = 0;               // new games added to the library
    int skippedDuplicates = 0;   // games already in the library (same title + platform)
};

// Saves / loads the library as a CSV text file.
// Columns: platform,title,genre,year,rating,comment,bookmarked,played,detail
class FileManager {
public:
    // Throws FileException if the file cannot be written.
    static void save(const QString& path, const GameLibrary& library);

    // Replaces the library's content. A missing file is not an error (first run) and returns 0.
    // Throws FileException for unreadable files or malformed / invalid lines; the library is
    // left unchanged in that case.
    static int load(const QString& path, GameLibrary& library);

    // User-selected file: ADDS the games of the file to the library (duplicates are skipped).
    // Unlike load(), a missing file is an error. The file is checked completely first, so a bad
    // file changes nothing. Throws FileException.
    static ImportResult import(const QString& path, GameLibrary& library);

    // Copies a damaged file next to the original (name + ".corrupt-<date>") so it is not lost
    // when the app saves again. Returns the backup path, or an empty string if nothing was copied.
    static QString backupCorruptFile(const QString& path);

    // Exposed for testing.
    static QString toCsvLine(const QStringList& fields);
    static QStringList parseCsvLine(const QString& line);

private:
    static GameLibrary parseFile(const QString& path);   // throws FileException
};
