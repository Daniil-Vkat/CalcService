#include "Application.h"

#include "CalculatorError.h"
#include "Logger.h"

#include <exception>
#include <string>
#include <vector>

namespace calculator {

Application::Application(std::ostream& output) : output_(output) {}

void Application::run(int argc, char** argv) {
    try {
        getTask(argc, argv);

        if (helpRequested_) {
            printHelp();
            return;
        }

        makeCalculate();
        printResult();
    } catch (const CalculatorError& error) {
        // Ошибка сообщается только через журнал, без дублирования в поток вывода
        task_.status = error.status();
        Logger::instance().error(std::string("Error! ") + error.what());
        exitCode_ = 1;
    } catch (const std::exception&) {
        Logger::instance().critical("Error! Unknown error.");
        exitCode_ = 1;
    }
}

int Application::exitCode() const noexcept {
    return exitCode_;
}

void Application::getTask(int argc, char** argv) {
    std::vector<std::string> arguments;
    for (int index = 1; index < argc; ++index) {
        arguments.emplace_back(argv[index] != nullptr ? argv[index] : "");
    }

    // Справка: единственный аргумент --help или -h
    if (arguments.size() == 1 && (arguments.front() == "--help" || arguments.front() == "-h")) {
        helpRequested_ = true;
        return;
    }

    if (arguments.size() != 1) {
        throw InputError(Status::BadArgumentCount);
    }

    // Неизвестный флаг: JSON всегда начинается с '{'
    if (!arguments.front().empty() && arguments.front().front() == '-') {
        throw InputError(Status::UnknownOperation);
    }

    jsonText_ = arguments.front();
    Logger::instance().debug("Received JSON: " + jsonText_);

    task_ = parser_.parse(jsonText_);
}

void Application::makeCalculate() {
    engine_.evaluate(task_);

    // Ненулевой статус из ДЗ-1 превращается в исключение
    if (task_.status != Status::Ok) {
        throw CalculationError(task_.status);
    }
}

void Application::printResult() const {
    // Одно и то же представление выражения уходит в stdout и в журнал
    std::string expression;
    if (task_.operation == '!') {
        expression = std::to_string(task_.firstValue) + "!";
    } else {
        expression = std::to_string(task_.firstValue) + ' ' + task_.operation + ' ' +
                     std::to_string(task_.secondValue);
    }

    output_ << expression << " = " << task_.result << '\n';

    // Успешный расчёт фиксируется в журнале на уровне info:
    // операнды, операция и результат в том же читаемом виде.
    Logger::instance().info("Calculated: " + expression + " = " + std::to_string(task_.result));
}

void Application::printHelp() const {
    output_ << "Usage:\n"
            << "  calculator '<json>'   calculate the task described by a JSON string\n"
            << "  calculator --help     show this help message\n"
            << "\n"
            << "JSON format:\n"
            << "  {\"firstValue\": 10, \"operation\": \"+\", \"secondValue\": 5}\n"
            << "  {\"firstValue\": 5, \"operation\": \"!\"}\n"
            << "\n"
            << "Operations: + - * / ^ !\n"
            << "\n"
            << "Examples:\n"
            << "  calculator '{\"firstValue\": 10, \"operation\": \"+\", \"secondValue\": 5}'"
            << "  ->  10 + 5 = 15\n"
            << "  calculator '{\"firstValue\": 5, \"operation\": \"!\"}'" << "  ->  5! = 120\n";
}

} // namespace calculator
