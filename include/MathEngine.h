#pragma once

namespace calculator {

class Task;

// Адаптер над header-only библиотекой mathops из ДЗ-1.
// Подключает C-библиотеку libmath.h и переводит её статусы в статусы приложения.
// Заголовок библиотеки самодостаточен (все определения inline), поэтому его
// можно подключать из любой единицы трансляции.
class MathEngine {
  public:
    void evaluate(Task& task) const;
};

} // namespace calculator
