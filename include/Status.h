#pragma once

namespace calculator {

// Статус выполнения операции. Перенесён из ДЗ-1 без изменения состава значений.
enum class Status {
    Ok,
    DivisionByZero,
    UnknownOperation,
    BadArgumentCount,
    InvalidNumber,
    Overflow,
    NegativeExponent,
    NegativeFactorial
};

} // namespace calculator
