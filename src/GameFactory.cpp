#include "GameFactory.h"
#include "ConsoleGame.h"
#include "GameException.h"
#include "PCGame.h"

std::unique_ptr<Game> makeGame(const QString& platform, const GameInfo& info, const QString& detail) {
    const QString p = platform.trimmed();
    const QString d = detail.trimmed();
    if (p.compare("PC", Qt::CaseInsensitive) == 0)
        return std::make_unique<PCGame>(info, d.isEmpty() ? QString("Steam") : d);
    if (p.compare("Console", Qt::CaseInsensitive) == 0)
        return std::make_unique<ConsoleGame>(info, d.isEmpty() ? QString("PlayStation 5") : d);
    throw ValidationException("Unknown platform: " + platform);
}
