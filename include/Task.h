#pragma once

#include "Status.h"

namespace calculator {

// Описание задачи: операнды, операция, результат и статус выполнения.
// Операнды и результат — int: более широкие значения отвергаются при разборе JSON.
struct Task {
    int firstValue{0};
    char operation{'\0'};
    int secondValue{0};
    int result{0};
    Status status{Status::Ok};
};

} // namespace calculator
