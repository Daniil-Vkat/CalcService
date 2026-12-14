#include "CalculatorError.h"

namespace calculator {

CalculatorError::CalculatorError(const std::string& message, Status status)
    : std::runtime_error(message), status_(status) {}

Status CalculatorError::status() const noexcept {
    return status_;
}

const char* CalculatorError::textFor(Status status) {
    switch (status) {
    case Status::DivisionByZero:
        return "Division by zero!";
    case Status::UnknownOperation:
        return "Unknown operation!";
    case Status::BadArgumentCount:
        return "Bad argument count.";
    case Status::InvalidNumber:
        return "Invalid number!";
    case Status::Overflow:
        return "Overflow!";
    case Status::NegativeExponent:
        return "Negative exponent is not supported!";
    case Status::NegativeFactorial:
        return "Factorial of a negative number is undefined!";
    case Status::Ok:
        break;
    }
    return "Unknown error.";
}

} // namespace calculator
