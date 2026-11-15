#pragma once
#include <memory>
#include "Game.h"

// Creates the right derived class from a platform name ("PC" / "Console").
// Throws ValidationException for an unknown platform.
std::unique_ptr<Game> makeGame(const QString& platform, const GameInfo& info, const QString& detail);
