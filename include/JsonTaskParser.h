#pragma once

#include "Task.h"

#include <string>

namespace calculator {

// Преобразует JSON-строку в задачу.
// При некорректных данных бросает InputError.
class JsonTaskParser {
  public:
    Task parse(const std::string& jsonText) const;
};

} // namespace calculator
