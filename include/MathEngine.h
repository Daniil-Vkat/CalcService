#pragma once

namespace calculator {

class Task;

// Адаптер над header-only библиотекой mathops из ДЗ-1.
// Единственное место проекта, где подключается C-библиотека libmath.h:
// она не подключается в других единицах трансляции, чтобы не нарушить ODR.
class MathEngine {
  public:
    void evaluate(Task& task) const;
};

} // namespace calculator
