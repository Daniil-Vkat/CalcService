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

    // Целое число по ключу. Поддерживаются только значения, помещающиеся в long long.
    auto readInteger = [&document](const char* field) -> long long {
        const auto iterator = document.find(field);
        if (iterator == document.end()) {
            throw InputError(std::string("Missing required field: \"") + field + "\".",
                             Status::BadArgumentCount);
        }

        const json& value = *iterator;
        if (value.is_number_unsigned()) {
            const auto raw = value.get<unsigned long long>();
            if (raw > static_cast<unsigned long long>(std::numeric_limits<long long>::max())) {
                throw InputError(Status::InvalidNumber);
            }
            return static_cast<long long>(raw);
        }

        if (!value.is_number_integer()) {
            throw InputError(Status::InvalidNumber);
        }

        return value.get<long long>();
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
