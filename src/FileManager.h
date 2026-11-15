#pragma once
#include <QString>
#include <QStringList>
#include "GameLibrary.h"

// Saves / loads the library as a CSV text file.
// Columns: platform,title,genre,year,rating,comment,bookmarked,played,detail
class FileManager {
public:
    // Throws FileException if the file cannot be written.
    static void save(const QString& path, const GameLibrary& library);

    // Replaces the library's content. A missing file is not an error (first run) and returns 0.
    // Throws FileException for unreadable files or malformed / invalid lines.
    static int load(const QString& path, GameLibrary& library);

    // Exposed for testing.
    static QString toCsvLine(const QStringList& fields);
    static QStringList parseCsvLine(const QString& line);
};
