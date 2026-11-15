#pragma once
#include <stdexcept>
#include <QString>

// Base class for every error raised by Game List.
class GameException : public std::runtime_error {
public:
    explicit GameException(const QString& message)
        : std::runtime_error(message.toStdString()), message_(message) {}
    QString message() const { return message_; }
private:
    QString message_;
};

class ValidationException : public GameException { public: using GameException::GameException; };
class DuplicateGameException : public GameException { public: using GameException::GameException; };
class NotFoundException : public GameException { public: using GameException::GameException; };
class FileException : public GameException { public: using GameException::GameException; };
