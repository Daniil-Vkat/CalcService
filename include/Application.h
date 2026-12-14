#pragma once

#include "JsonTaskParser.h"
#include "MathEngine.h"
#include "Task.h"

#include <iostream>
#include <string>

namespace calculator {

// Приложение: разбор аргументов командной строки, вычисление и вывод результата.
// Ошибки передаются исключениями и попадают в журнал с прежним префиксом "Error!".
class Application {
  public:
    explicit Application(std::ostream& output = std::cout);

    void run(int argc, char** argv);

    int exitCode() const noexcept;

  private:
    // Получить задачу из аргументов командной строки
    void getTask(int argc, char** argv);

    // Выполнить операцию над задачей
    void makeCalculate();

    void printResult() const;

    void printHelp() const;

  private:
    std::ostream& output_;
    JsonTaskParser parser_;
    MathEngine engine_;
    Task task_;
    std::string jsonText_;
    bool helpRequested_{false};
    int exitCode_{0};
};

} // namespace calculator
