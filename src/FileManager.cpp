#include "FileManager.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTextStream>
#include <QtGlobal>
#include "GameException.h"
#include "GameFactory.h"

namespace {


void useUtf8(QTextStream& stream) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    stream.setEncoding(QStringConverter::Utf8);
#else
    stream.setCodec("UTF-8");
#endif
}

const char* kHeader = "platform,title,genre,year,rating,comment,bookmarked,played,detail";
constexpr int kFieldCount = 9;

// Keeps one record on one line: "\" -> "\\", newline -> "\n".
QString escapeText(const QString& text) {
    QString out;
    for (const QChar c : text) {
        if (c == '\\')      out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else                out += c;
    }
    return out;
}

QString unescapeText(const QString& text) {
    QString out;
    for (int i = 0; i < text.size(); ++i) {
        if (text[i] == '\\' && i + 1 < text.size()) {
            ++i;
            out += (text[i] == 'n') ? QChar('\n') : text[i];
        } else {
            out += text[i];
        }
    }
    return out;
}

}  // namespace

QString FileManager::toCsvLine(const QStringList& fields) {
    QStringList quoted;
    for (const QString& f : fields) {
        QString q = f;
        q.replace('"', "\"\"");
        quoted << "\"" + q + "\"";
    }
    return quoted.join(',');
}

QStringList FileManager::parseCsvLine(const QString& line) {
    QStringList fields;
    QString current;
    bool inQuotes = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { current += '"'; ++i; }
                else inQuotes = false;
            } else {
                current += c;
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            fields << current;
            current.clear();
        } else {
            current += c;
        }
    }
    fields << current;
    return fields;
}

void FileManager::save(const QString& path, const GameLibrary& library) {
    const QFileInfo info(path);
    if (!info.dir().exists() && !QDir().mkpath(info.dir().absolutePath()))
        throw FileException("Could not create folder: " + info.dir().absolutePath());

    QSaveFile file(path);   // writes to a temp file first, so a crash cannot corrupt the old data
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        throw FileException("Could not open file for writing: " + path);

    QTextStream out(&file);
    useUtf8(out);
    out << kHeader << '\n';
    for (const auto& ptr : library.games()) {
        const Game& g = *ptr;
        out << toCsvLine({ g.platform(), escapeText(g.title()), escapeText(g.genre()),
                           QString::number(g.releaseYear()), QString::number(g.rating()),
                           escapeText(g.comment()), g.isBookmarked() ? "1" : "0",
                           g.isPlayed() ? "1" : "0", escapeText(g.platformDetail()) })
            << '\n';
    }
    out.flush();
    if (!file.commit())
        throw FileException("Could not save file: " + path);
}

int FileManager::load(const QString& path, GameLibrary& library) {
    QFile file(path);
    if (!file.exists()) return 0;
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        throw FileException("Could not open file for reading: " + path);

    QTextStream in(&file);
    useUtf8(in);

    GameLibrary loaded;   // only replace the real library if the whole file is valid
    int lineNo = 0;
    while (!in.atEnd()) {
        const QString line = in.readLine();
        ++lineNo;
        if (lineNo == 1 && line.startsWith("platform,")) continue;   // header
        if (line.trimmed().isEmpty()) continue;

        const QStringList f = parseCsvLine(line);
        if (f.size() != kFieldCount)
            throw FileException(QString("Line %1: expected %2 fields but found %3.")
                                    .arg(lineNo).arg(kFieldCount).arg(f.size()));
        bool okYear = false, okRating = false;
        GameInfo info;
        info.title       = unescapeText(f[1]);
        info.genre       = unescapeText(f[2]);
        info.releaseYear = f[3].toInt(&okYear);
        info.rating      = f[4].toInt(&okRating);
        info.comment     = unescapeText(f[5]);
        info.bookmarked  = (f[6] == "1");
        info.played      = (f[7] == "1");
        if (!okYear || !okRating)
            throw FileException(QString("Line %1: year or rating is not a number.").arg(lineNo));
        try {
            loaded.add(makeGame(f[0], info, unescapeText(f[8])));
        } catch (const GameException& e) {
            throw FileException(QString("Line %1: %2").arg(lineNo).arg(e.message()));
        }
    }
    const int count = static_cast<int>(loaded.size());
    library = std::move(loaded);
    return count;
}
