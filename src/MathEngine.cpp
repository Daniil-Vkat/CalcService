#include "MathEngine.h"

#include "Task.h"

#include "libmath.h"

namespace calculator {

void MathEngine::evaluate(Task& task) const {
    // Статусы C-библиотеки переносятся в статусы приложения
    auto convert = [](math::Status status) -> Status {
        switch (status) {
        case math::Status::Ok:
            return Status::Ok;
        case math::Status::DivisionByZero:
            return Status::DivisionByZero;
        case math::Status::UnknownOperation:
            return Status::UnknownOperation;
        case math::Status::BadArgumentCount:
            return Status::BadArgumentCount;
        case math::Status::InvalidNumber:
            return Status::InvalidNumber;
        case math::Status::Overflow:
            return Status::Overflow;
        case math::Status::NegativeExponent:
            return Status::NegativeExponent;
        case math::Status::NegativeFactorial:
            return Status::NegativeFactorial;
        }
        return Status::UnknownOperation;
    };

    math::Task nativeTask;
    nativeTask.value1 = task.firstValue;
    nativeTask.operation = task.operation;
    nativeTask.value2 = task.secondValue;

    math::calculate(nativeTask);

    task.result = nativeTask.result;
    task.status = convert(nativeTask.status);
}

} // namespace calculator
