#include "Logger.h"

#include <spdlog/sinks/ostream_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <memory>
#include <ostream>

namespace calculator {

// Реализация целиком скрыта от пользователей Logger
class Logger::Impl {
  public:
    Impl() : logger(makeLogger(makeDefaultSink())) {}

    // Единый формат записей журнала
    static const char* pattern() {
        return "[%Y-%m-%d %H:%M:%S.%e] [%l] %v";
    }

    static std::shared_ptr<spdlog::sinks::sink> makeDefaultSink() {
        return std::make_shared<spdlog::sinks::stderr_color_sink_mt>();
    }

    static std::shared_ptr<spdlog::logger>
    makeLogger(const std::shared_ptr<spdlog::sinks::sink>& sink) {
        auto created = std::make_shared<spdlog::logger>("calculator", sink);
        created->set_pattern(pattern());
        created->set_level(spdlog::level::info);
        created->flush_on(spdlog::level::info);
        return created;
    }

    std::shared_ptr<spdlog::logger> logger;
};

Logger::Logger() : impl_(std::make_unique<Impl>()) {}

Logger::~Logger() = default;

Logger& Logger::instance() {
    static Logger logger; // Синглтон Мейерса: создаётся при первом обращении
    return logger;
}

void Logger::setLevel(Level level) {
    spdlog::level::level_enum nativeLevel = spdlog::level::off;

    switch (level) {
    case Level::Trace:
        nativeLevel = spdlog::level::trace;
        break;
    case Level::Debug:
        nativeLevel = spdlog::level::debug;
        break;
    case Level::Info:
        nativeLevel = spdlog::level::info;
        break;
    case Level::Warn:
        nativeLevel = spdlog::level::warn;
        break;
    case Level::Error:
        nativeLevel = spdlog::level::err;
        break;
    case Level::Critical:
        nativeLevel = spdlog::level::critical;
        break;
    case Level::Off:
        nativeLevel = spdlog::level::off;
        break;
    }

    impl_->logger->set_level(nativeLevel);
}

void Logger::setOutputStream(std::ostream& stream) {
    const auto level = impl_->logger->level();
    impl_->logger = Impl::makeLogger(std::make_shared<spdlog::sinks::ostream_sink_mt>(stream));
    impl_->logger->set_level(level);
}

// Сообщение передаётся как аргумент формата: фигурные скобки в тексте
// (например, в JSON) не воспринимаются как подстановки.
void Logger::trace(const std::string& message) {
    impl_->logger->trace("{}", message);
}

void Logger::debug(const std::string& message) {
    impl_->logger->debug("{}", message);
}

void Logger::info(const std::string& message) {
    impl_->logger->info("{}", message);
}

void Logger::warn(const std::string& message) {
    impl_->logger->warn("{}", message);
}

void Logger::error(const std::string& message) {
    impl_->logger->error("{}", message);
}

void Logger::critical(const std::string& message) {
    impl_->logger->critical("{}", message);
}

} // namespace calculator
