#include "ApplicationRunner.h"

#include "Application.h"
#include "Logger.h"

#include <sstream>
#include <string>
#include <vector>

namespace calculator::test {

void ApplicationRunner::run(const std::vector<std::string>& arguments) {
    // argv: имя программы + переданные аргументы
    std::vector<std::string> tokens{"calculator"};
    tokens.insert(tokens.end(), arguments.begin(), arguments.end());

    std::vector<char*> argv;
    argv.reserve(tokens.size() + 1);
    for (auto& token : tokens) {
        argv.push_back(token.data());
    }
    argv.push_back(nullptr);

    std::ostringstream output;
    std::ostringstream log;

    // Сообщения об ошибках приложение пишет в журнал — направляем его в поток теста
    Logger::instance().setOutputStream(log);
    Logger::instance().setLevel(Logger::Level::Info);

    Application application(output);
    application.run(static_cast<int>(tokens.size()), argv.data());

    output_ = output.str();
    log_ = log.str();
    exitCode_ = application.exitCode();

    // Возвращаем журнал на стандартный поток: поток теста сейчас будет уничтожен
    Logger::instance().setOutputStream(std::cerr);
}

const std::string& ApplicationRunner::output() const noexcept {
    return output_;
}

const std::string& ApplicationRunner::log() const noexcept {
    return log_;
}

int ApplicationRunner::exitCode() const noexcept {
    return exitCode_;
}

} // namespace calculator::test
