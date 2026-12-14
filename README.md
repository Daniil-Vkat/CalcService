# CalcService

Консольный калькулятор на C++17, переписанный в объектно-ориентированном стиле.
Задача описывается JSON-строкой и передаётся одним аргументом командной строки.
Математика вынесена во внешнюю header-only библиотеку `mathops` (`libmath.h`) из
отдельного репозитория [CALCULAT](https://github.com/Daniil-Vkat/CALCULAT):
операнды и результат — `int`, определения функций в заголовке `inline`.

## Требования

- CMake 3.16 или выше, компилятор с поддержкой C++17.
- Сетевой доступ при первой конфигурации: `FetchContent` скачивает `CALCULAT`,
  `nlohmann/json`, `spdlog` и `GoogleTest`.

## Сборка

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Исполняемый файл — `build/calculator`.

Чтобы собрать против локального клона библиотеки (например, пока правка
`libmath.h` не запушена в `main`), укажите его явно:

```bash
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_CALCULAT=/path/to/CALCULAT
```

## Запуск

```bash
calculator '<json>'
calculator --help        # или -h
```

### Формат JSON

| Поле | Тип | Обязательность | Назначение |
| :--- | :--- | :--- | :--- |
| `firstValue` | целое число | всегда | первый операнд (для `!` — число под факториал) |
| `operation` | строка из одного символа | всегда | одна из операций `+ - * / ^ !` |
| `secondValue` | целое число | все операции, кроме `!` | второй операнд |

Правила:

- JSON-строка передаётся целиком и обязательно в кавычках — их снимает оболочка, а не программа.
- Числа должны быть целыми и помещаться в `int` (диапазон от `-2 147 483 648` до `2 147 483 647`).
  Строки, `bool`, `null` и дробные значения не принимаются; значение вне диапазона — ошибка ввода,
  а не усечение.
- Неизвестные поля игнорируются, порядок полей не важен, форматирование (пробелы, переводы строк) допустимо.
- Для факториала `secondValue` не требуется и, если указан, игнорируется.

Примеры:

```bash
./build/calculator '{"firstValue": 10, "operation": "+", "secondValue": 5}'   # 10 + 5 = 15
./build/calculator '{"firstValue": 7, "operation": "/", "secondValue": 2}'    # 7 / 2 = 3
./build/calculator '{"firstValue": 5, "operation": "!"}'                      # 5! = 120
```

### Вывод и коды возврата

- Успех: строка результата в `stdout` (`10 + 5 = 15`, `5! = 120`), код возврата `0`.
  Тот же расчёт дополнительно фиксируется в журнале на уровне `info`:
  `Calculated: 10 + 5 = 15`.
- Ошибка: одна запись в журнале с прежним текстом `Error! ...`, код возврата `1`.
  Сообщение об ошибке не дублируется в другие потоки.

| Ситуация | Текст ошибки |
| :--- | :--- |
| деление на ноль | `Division by zero!` |
| переполнение (`int`) | `Overflow!` |
| отрицательная степень | `Negative exponent is not supported!` |
| отрицательный факториал | `Factorial of a negative number is undefined!` |
| неизвестная операция | `Unknown operation!` |
| лишние/отсутствующие аргументы | `Bad argument count.` |
| нечисловое или нецелое значение | `Invalid number: "<поле>" must be an integer in the range [-2147483648, 2147483647].` |
| некорректный JSON | `Invalid JSON!` / `Invalid JSON: an object is expected!` |
| отсутствует обязательное поле | `Missing required field: "<имя>".` |

### Журнал

Логирование выполнено на `spdlog`. Доступ к логгеру — через синглтон Мейерса
`calculator::Logger::instance()`; библиотека логирования и её типы скрыты за pimpl,
поэтому остальной код о ней не знает. По умолчанию: поток — `stderr`, уровень — `info`,
формат — `[время] [уровень] сообщение`.

## Тесты

Собраны на GoogleTest и проверяют наблюдаемое поведение программы (вывод, журнал, код
возврата), а не детали реализации.

```bash
ctest --test-dir build --output-on-failure
# либо напрямую
./build/calculator_tests
```

Тесты собираются по умолчанию; отключаются опцией `-DENABLE_TESTING=OFF`.

## Архитектура

| Класс / файл | Роль |
| :--- | :--- |
| `Task`, `Status` (`include/Task.h`, `include/Status.h`) | модель задачи: операнды, операция, результат, статус выполнения |
| `JsonTaskParser` | превращает JSON-строку в `Task`, бросает `InputError` |
| `MathEngine` | адаптер над `libmath.h`: переводит статусы библиотеки в статусы приложения |
| `Logger` | синглтон Мейерса над логгером, spdlog полностью скрыт |
| `CalculatorError`, `InputError`, `CalculationError` | иерархия исключений, хранит `Status` |
| `Application` | разбор аргументов, расчёт, вывод результата и справки |
| `main.cpp` | только точка входа |

Статус выполнения операции из ДЗ-1 сохранён в `Task::status`; ошибки расчёта
преобразуются в исключения, а не в коды возврата.

## Форматирование и статический анализ

```bash
# только форматирование
cmake -S . -B build -DENABLE_CLANG_FORMAT=ON
cmake --build build --target format          # отформатировать
cmake --build build --target format-check    # проверить (CI)

# только clang-tidy
cmake -S . -B build -DENABLE_CLANG_TIDY=ON
cmake --build build --target tidy            # диагностика
cmake --build build --target tidy-fix        # автоисправления
```

Установка инструментов (Ubuntu/Debian): `sudo apt install clang-format clang-tidy`.

## Установка

```bash
cmake --install build                 # в CMAKE_INSTALL_PREFIX, по умолчанию /usr/local/bin
```
