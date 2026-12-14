#pragma once

#include "Status.h"

#include <stdexcept>
#include <string>

namespace calculator {

// Базовое исключение приложения. Хранит статус выполнения операции из ДЗ-1.
class CalculatorError : public std::runtime_error {
  public:
    CalculatorError(const std::string& message, Status status);

    Status status() const noexcept;

  protected:
    // Текст ошибки, закреплённый за статусом ещё в ДЗ-1
    static const char* textFor(Status status);

  private:
    Status status_;
};

// Некорректные входные данные: неверный JSON, отсутствующие поля, лишние аргументы
class InputError : public CalculatorError {
  public:
    explicit InputError(Status status) : CalculatorError(textFor(status), status) {}

    InputError(const std::string& message, Status status) : CalculatorError(message, status) {}
};

// Ошибка вычисления: деление на ноль, переполнение, отрицательная степень и т.п.
class CalculationError : public CalculatorError {
  public:
    explicit CalculationError(Status status) : CalculatorError(textFor(status), status) {}
};

} // namespace calculator
