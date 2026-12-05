#pragma once

#include "Status.h"

namespace calculator {

// Описание задачи: операнды, операция, результат и статус выполнения.
struct Task {
    long long firstValue{0};
    char operation{'\0'};
    long long secondValue{0};
    long long result{0};
    Status status{Status::Ok};
};

} // namespace calculator
