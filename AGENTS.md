# AGENTS.md — CalcService

Контекст для ИИ-агентов. Только факты из репозитория.

## 1. Назначение и границы

Консольный калькулятор на C++17: `main.cpp` разбирает аргументы командной строки и вызывает
математику из внешней header-only библиотеки `mathops` (namespace `math`, заголовок `libmath.h`).

- **В этом репозитории нет своей математики.** `libmath` подтягивается на этапе конфигурации
  через `FetchContent` из `https://github.com/Daniil-Vkat/CALCULAT.git` (ветка `main`).
- Один запуск — одна операция над двумя целыми `long long`. Нет выражений, скобок, переменных,
  истории, ввода из файла, REPL и партии операций.
- Нет тестов, CI и своего `.gitignore`.

## 2. Структура

| Путь | Роль |
| :--- | :--- |
| `CMakeLists.txt` | Единственный файл сборки: таргет `calculator`, FetchContent, цели линтеров, `install` |
| `main.cpp` | Весь CLI: `parseNumber`, `printUsage`, `parse`, `output`, `run`, `main` |
| `README.md` | Пользовательская документация (частично расходится с кодом, см. §9) |
| `.clang-format` | Стиль: LLVM, отступ 4, лимит 100, `PointerAlignment: Left` |
| `.clang-tidy` | Набор проверок `*` с исключениями, `HeaderFilterRegex: '.*'` |
| `.vscode/settings.json` | Указывает `cmake.sourceDirectory` на пустой `calculat_demo/` (не на корень) |
| `calculat_demo/` | Пустой каталог, в git не отслеживается |
| `build/` | Артефакты и кэш FetchContent (`_deps/`). В git не входит, но и не игнорируется |

`libmath` в дереве исходников отсутствует; после конфигурации лежит в
`build/_deps/calculat-src/` (`include/libmath.h`, `test/test.cpp`).

## 3. Сборка и запуск

Требования: CMake ≥ 3.14 по корневому файлу, но зависимость объявляет `3.16` → фактически ≥ 3.16.
Компилятор с C++17. На конфигурации нужен сетевой доступ к GitHub (FetchContent).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/calculator 10 + 5
./build/calculator 5 '!'
./build/calculator -h
```

- Имя таргета и бинарника — `calculator` (`project(calculator ...)`, `add_executable(${PROJECT_NAME} ...)`).
- `build/compile_commands.json` пишется всегда (`CMAKE_EXPORT_COMPILE_COMMANDS ON`).
- `cmake --install build` кладёт бинарник в `/usr/local/bin/calculator` (путь задан абсолютным).
- Флаги качества кода (по умолчанию `OFF`): `-DENABLE_CLANG_FORMAT=ON` → цели `format`,
  `format-check`; `-DENABLE_CLANG_TIDY=ON` → `tidy`, `tidy-fix`; `-DENABLE_CLANG_TIDY_ON_BUILD=ON`
  встраивает анализ в сборку.
- `ENABLE_CLANG_TIDY=ON` вместе с `ENABLE_CLANG_TIDY_ON_BUILD=ON` ломает конфигурацию:
  `set_target_properties(main ...)` ссылается на несуществующий таргет (реальный — `calculator`).

## 4. Связь с libmath

| Что | Значение |
| :--- | :--- |
| Тип библиотеки | `INTERFACE` (header-only), объявлена в CMakeLists зависимости |
| Таргет | `mathops` |
| Include-путь | `target_include_directories(mathops INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)` → `build/_deps/calculat-src/include` |
| Подключение | `target_link_libraries(calculator PRIVATE mathops)` |
| В коде | `#include "libmath.h"`, `using namespace math;` |
| Фиксация версии | `GIT_TAG main`, `GIT_SHALLOW TRUE` — не привязано к тегу/SHA |
| Флаги | `-Wall -Wextra -Wpedantic -Werror` применяются только к `calculator`, не к `mathops` |

## 5. Публичный API `libmath`

Ошибки — только через `enum class Status` и выходной параметр `long long& out`. Исключений,
`std::optional`, `assert` и числовых кодов возврата нет.

```cpp
namespace math {
enum class Status { Ok, DivisionByZero, UnknownOperation, BadArgumentCount,
                    InvalidNumber, Overflow, NegativeExponent, NegativeFactorial };

struct Task {
    long long value1 = 0;
    char operation = '\0';
    long long value2 = 0;
    Status status = Status::Ok;
    long long result = 0;
};

Status addition(long long a, long long b, long long& out);
Status subtraction(long long a, long long b, long long& out);
Status multiplication(long long a, long long b, long long& out);
Status division(long long a, long long b, long long& out);
Status power(long long a, long long b, long long& out);
Status factorial(long long n, long long& out);
void   calculate(Task& task);   // switch по task.operation, пишет task.status/task.result
}
```

Семантика, подтверждённая кодом: переполнение ловится `__builtin_*_overflow`; `a / 0` →
`DivisionByZero`; `LLONG_MIN / -1` → `Overflow`; отрицательная степень → `NegativeExponent`;
`n < 0` в факториале → `NegativeFactorial`; `n > 20` → `Overflow`; `0! == 1! == 1`; `a^0 == 1`.

Все определения — не `inline` и не шаблонные, прямо в заголовке: при подключении в двух единицах
трансляции будет нарушение ODR. Сейчас TU один (`main.cpp`).

## 6. CLI-контракт

Позиционные аргументы; `getopt` используется только для `-h` (строка опций `"+h"`, т.е. разбор
останавливается на первом не-опционном аргументе).

| Форма | Результат |
| :--- | :--- |
| `calculator <num1> <op> <num2>` | `op` — ровно один символ; любой символ уходит в `calculate`, неизвестный даёт `UnknownOperation` |
| `calculator <num> !` | Второй аргумент должен быть ровно `!` |
| `calculator <num>!` | Слитная форма, длина токена ≤ 64 байт, иначе `InvalidNumber` |
| `calculator -h` | Только первым аргументом; печатает справку |
| иное число аргументов | `BadArgumentCount` |
| неизвестный флаг (`-x`) | `UnknownOperation` |

- Числа: `strtoll(..., 10)` с проверкой, что потреблена вся строка; `errno`/`ERANGE` не проверяется.
- Все сообщения, включая ошибки, идут в `stdout` через `printf` с префиксом `Error!`; `stderr` не используется.
- Код выхода всегда `0` (`main` возвращает литерал `0`); коды ошибок не различаются.
- Поддерживаемые операции: `+ - * / ^ !`.

## 7. Соглашения кода

- C++17, `CMAKE_CXX_EXTENSIONS OFF`, без зависимостей кроме `libmath`; используются `<cstdio>`,
  `<cstdlib>`, `<cstring>`, `<unistd.h>` (POSIX).
- Именование: функции — `camelBack` (`parseNumber`, `printUsage`), типы — `CamelCase` (`Task`,
  `Status`), перечисления — `CamelCase` (`DivisionByZero`); файлы — нижний регистр (`main.cpp`).
- `namespace math` для всей библиотеки; в `main.cpp` — `using namespace math;`.
- Форматирование: `.clang-format` (LLVM, 4 пробела, 100 колонок, фигурные скобки прицепные,
  `NamespaceIndentation: None`).
- clang-tidy: включено `*`; отключены `modernize-use-trailing-return-type`,
  `readability-identifier-naming`, `llvm-header-guard`, `cppcoreguidelines-avoid-c-arrays`,
  `cppcoreguidelines-pro-bounds-array-to-pointer-decay`, `fuchsia-*`; `WarningsAsErrors` пуст.
- Комментарии в коде — по-русски, короткие, по делу.

## 8. Рецепты

### Добавить математическую операцию

1. Править нужно **репозиторий `CALCULAT`**, а не этот: в `include/libmath.h` добавить функцию
   вида `Status mod(long long a, long long b, long long& out)` — вернуть `Status`, писать результат
   в `out`, проверять переполнение `__builtin_*_overflow`, не бросать исключений.
2. Там же зарегистрировать её в `calculate(Task&)`: новый `case '<символ>'`.
3. В этом репозитории при необходимости расширить `parse` (`main.cpp`): сейчас в `case 3`
   требуется ровно один символ операции (`strlen(...) != 1`), поэтому многосимвольные операции
   (`mod`, `sqrt`) без правки парсера недоступны.
4. Обновить `printUsage` и `README.md` (сейчас они описывают другой синтаксис, см. §9).
5. Локальная проверка без правки зависимости: сконфигурировать с
   `-DFETCHCONTENT_SOURCE_DIR_CALCULAT=/путь/к/клону/CALCULAT` либо дождаться обновления `main`.
6. Прогнать `format`/`tidy` при включённых опциях. Новые `.cpp` в этом репозитории нужно добавить
   в `PROJECT_SOURCES` (`CMakeLists.txt`), иначе линтеры их не увидят.

### Добавить тест

Инфраструктуры тестов в этом репозитории нет: нет CTest (`enable_testing`/`add_test`), нет
GTest/Catch2, нет каталога `test/`. В зависимости `CALCULAT` есть `test/test.cpp` — обычный
`main()` без фреймворка и без ассертов, подключённый как исполняемый файл `test_math`; как
автотест он не регистрируется. Чтобы завести тесты здесь, потребуется решить вопрос каркаса
(см. §10) — существующего образца для копирования нет.

## 9. Известные ограничения и технический долг

- `-h` печатает справку, а затем лишнюю строку `0  <NUL> 0 = 0`: `parse` возвращает `false` со
  `Status::Ok`, `output` печатает результат при `operation == '\0'`.
- Ошибки уходят в `stdout`, код выхода всегда `0` — скрипты не могут отличить успех от ошибки.
- `parseNumber` не проверяет `errno` после `strtoll`: слишком длинное число молча обрезается до
  `LLONG_MAX`/`LLONG_MIN` вместо `InvalidNumber`.
- Расхождение документации и кода: `README.md` описывает `-a <n1> -o <op> -b <n2>`, чего в
  `parse` нет; `printUsage` называет бинарник `./calc`, README — `./main`, реально — `calculator`.
- `FetchContent` с `GIT_TAG main` не воспроизводим и требует сети при каждой чистой конфигурации.
- Не-`inline` определения в заголовке `libmath.h` — потенциальное ODR-нарушение при росте проекта.
- Факториал реализован рекурсией с жёстким пределом `n > 20` (ограничение `long long`, не алгоритма).
- `CMAKE_EXTENSIONS OFF` в CMakeLists зависимости — опечатка вместо `CMAKE_CXX_EXTENSIONS`.
- Нет `.gitignore`: `build/` и `.vscode/` видны в `git status`.
- `.vscode/settings.json` указывает на пустой `calculat_demo/`, а не на корень репозитория.
- Нет CI-конфигов, нет `install`-правил у зависимости, нет версионирования.

## 10. Открытые вопросы к владельцу

1. Где должна жить `libmath`: остаётся отдельным репозиторием или переезжает в этот как подкаталог?
2. Какой CLI считать контрактом — позиционный (код) или `-a/-o/-b` (README)? Обновлять ли README?
3. Нужны ли ненулевые коды выхода и вывод ошибок в `stderr`?
4. Зафиксировать зависимость тегом/SHA вместо `main`?
5. Какой каркас тестов и где их размещать (CTest + свой `test/` или тесты в `CALCULAT`)?
6. Требование «без STL» из README актуально? Код уже использует `<cstdio>/<cstdlib>/<cstring>`,
   а `libmath.h` — `<climits>`.
7. Целевое имя бинарника: `calculator` (сейчас) или `main`/`calc` (как в README и справке)?
