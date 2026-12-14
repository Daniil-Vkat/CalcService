#include "JsonTaskParser.h"

#include "CalculatorError.h"

#include <nlohmann/json.hpp>

#include <limits>
#include <string>

namespace calculator {

Task JsonTaskParser::parse(const std::string& jsonText) const {
    using json = nlohmann::json;

    json document;
    try {
        document = json::parse(jsonText);
    } catch (const json::exception&) {
        throw InputError("Invalid JSON!", Status::BadArgumentCount);
    }

    if (!document.is_object()) {
        throw InputError("Invalid JSON: an object is expected!", Status::BadArgumentCount);
    }

    // Понятное сообщение об ошибке числа: имя поля и допустимый диапазон
    auto invalidNumberError = [](const char* field) {
        return InputError(std::string("Invalid number: \"") + field +
                              "\" must be an integer in the range [" +
                              std::to_string(std::numeric_limits<int>::min()) + ", " +
                              std::to_string(std::numeric_limits<int>::max()) + "].",
                          Status::InvalidNumber);
    };

    // Целое число по ключу. Допускаются только значения из диапазона int:
    // нецелый тип (дробное, строка, bool, null) и значение вне границ —
    // ошибка ввода, тихого усечения нет.
    auto readInteger = [&document, &invalidNumberError](const char* field) -> int {
        const auto iterator = document.find(field);
        if (iterator == document.end()) {
            throw InputError(std::string("Missing required field: \"") + field + "\".",
                             Status::BadArgumentCount);
        }

        const json& value = *iterator;

        // is_number_integer() истинно для знаковых и беззнаковых целых,
        // но ложно для bool, строк, null и чисел с плавающей точкой.
        if (!value.is_number_integer()) {
            throw invalidNumberError(field);
        }

        long long raw = 0;
        if (value.is_number_unsigned()) {
            const auto magnitude = value.get<unsigned long long>();
            if (magnitude > static_cast<unsigned long long>(std::numeric_limits<int>::max())) {
                throw invalidNumberError(field);
            }
            raw = static_cast<long long>(magnitude);
        } else {
            raw = value.get<long long>();
        }

        if (raw < std::numeric_limits<int>::min() || raw > std::numeric_limits<int>::max()) {
            throw invalidNumberError(field);
        }

        return static_cast<int>(raw);
    };

    // Операция — строка ровно из одного символа
    auto readOperation = [&document]() -> char {
        const auto iterator = document.find("operation");
        if (iterator == document.end()) {
            throw InputError("Missing required field: \"operation\".", Status::BadArgumentCount);
        }

        if (!iterator->is_string()) {
            throw InputError(Status::UnknownOperation);
        }

        const auto text = iterator->get<std::string>();
        if (text.size() != 1) {
            throw InputError(Status::UnknownOperation);
        }

        return text.front();
    };

    Task task;
    task.firstValue = readInteger("firstValue");
    task.operation = readOperation();

    // Для факториала второй операнд не нужен
    if (task.operation != '!') {
        task.secondValue = readInteger("secondValue");
    }

    return task;
}

} // namespace calculator
