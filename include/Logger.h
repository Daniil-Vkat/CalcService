#pragma once

#include <iosfwd>
#include <memory>
#include <string>

namespace calculator {

// Синглтон Мейерса над подсистемой логирования.
// Наружу виден только этот интерфейс: используемая библиотека логирования
// и её типы полностью скрыты в реализации (pimpl), поэтому пользовательский
// код не зависит от деталей логгера.
class Logger {
  public:
    enum class Level { Trace, Debug, Info, Warn, Error, Critical, Off };

    static Logger& instance();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    void setLevel(Level level);

    // Куда писать журнал. По умолчанию — стандартный поток ошибок.
    void setOutputStream(std::ostream& stream);

    void trace(const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);

  private:
    Logger();
    ~Logger();

    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace calculator
