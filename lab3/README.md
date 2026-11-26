# Лабораторная работа №3. ООП, юнит-тестирование, сериализация

Структуры из ЛР1 и ЛР2: массив, односвязный и двусвязный списки, стек, очередь,
хеш-таблица (метод цепочек), АВЛ-дерево. Две реализации: C++ (`cpp/`) и Go (`go/`).

## Запуск

Нужно: `cmake`, `g++`, Google Test, Boost, Catch2 v3, `lcov` (или `gcovr`), Go 1.21+.

    # Ubuntu / Debian
    sudo apt install cmake g++ libgtest-dev libboost-dev catch2 lcov

    make cpp            # сборка и все C++ тесты (ctest)
    make cpp-coverage   # HTML-отчёты покрытия: coverage/cpp/<фреймворк>/index.html
    make cpp-bench      # бенчмарк C++
    make go             # тесты Go (первый раз нужен интернет: go mod tidy)
    make go-coverage    # HTML-отчёт: coverage/go/coverage.html
    make lint           # gofmt, go vet, clang-tidy (или предупреждения компилятора)

Если Google Test или Catch2 не установлены:
`make cpp CMAKE_ARGS="-DLR3_FETCH_GTEST=ON -DLR3_FETCH_CATCH2=ON"` (нужен интернет).

Программа (одна команда или ввод с клавиатуры):

    ./build/lr3_cpp --file db.bin --query 'MPUSH numbers 5'   # бинарная база
    ./build/lr3_cpp --file db.json --query 'MPUSH numbers 5'  # текстовая JSON-база
    ./build/lr3_cpp --file db.bin
    ./build/lr3_cpp --file db.json

## macOS

    xcode-select --install                       # компилятор и make
    brew install cmake googletest boost catch2 lcov go
    pip3 install gcovr                           # по желанию, вместо lcov
    brew install llvm                            # по желанию, для clang-tidy

Если скрипт пишет `permission denied`, при скачивании слетел бит запуска. Лечится так:

    chmod +x coverage_cpp.sh lint.sh go/test.sh cpp/tests/cli_test.sh

Либо запускать через интерпретатор: `bash lint.sh`, `sh go/test.sh`
(`make` делает именно так, ему бит запуска не нужен).

Homebrew на Apple Silicon ставит библиотеки в `/opt/homebrew`, CMake об этом нужно сказать:

    make cpp CMAKE_ARGS="-DCMAKE_PREFIX_PATH=$(brew --prefix)"
    make cpp-coverage CMAKE_ARGS="-DCMAKE_PREFIX_PATH=$(brew --prefix)"
    open coverage/cpp/catch2_structures_test/index.html

Тестовые программы лежат в `build/` и запускаются напрямую:
`./build/catch2_structures_test`, `./build/gtest_structures_test`,
`./build/boost_structures_test`, `./build/structures_test`.

## Что в C++ части

| Файл | Назначение |
|---|---|
| `include/structure.h` | абстрактный класс `Structure` - общий интерфейс всех структур |
| `array.h slist.h dlist.h stack.h queue.h hash_table.h tree.h` | классы структур, наследуют `Structure` |
| `structure.cpp` | фабрика `makeStructure(тип)` |
| `binary_io.h/.cpp` | запись и чтение чисел и строк в бинарном формате, все ошибки чтения - `DbError` |
| `serialization.h/.cpp` | текстовая JSON- и бинарная сериализация базы; формат выбирается по расширению файла |
| `serialization.h/.cpp` | бинарный файл с набором структур |
| `dispatch.h/.cpp` | выполнение одной CLI-команды (раньше было в `main.cpp`) |
| `commands.cpp`, `main.cpp` | разбор команд, ввод-вывод |

Каждый класс сам пишет и читает себя: `save(std::ostream&)` и `load(std::istream&)`.
Дерево сохраняется в прямом порядке с метками пустых мест, поэтому форма дерева
восстанавливается точно; после чтения проверяются порядок ключей, высоты и баланс.

Формат файла (числа - 4 байта, младший байт первым; строка - длина и байты):

    int MAGIC ("DSB3"), int VERSION (1), int число структур
    для каждой: строка имя, строка тип, данные структуры

Файлы старого формата (CBOR из stage15) не читаются: будет ошибка о неверном формате.
Обе версии поддерживают два отдельных формата базы данных: файл с расширением `.bin`
хранится в бинарном формате, а файл с любым другим расширением (например, `.json`) —
в обычном текстовом JSON. Форматы совместимы между C++ и Go: каждая версия читает и
записывает оба формата, поэтому базы можно переносить между реализациями.

    cd go
    go run . --file db.bin  --query 'SPUSH s hello'    # бинарный файл
    go run . --file db.json --query 'SPUSH s hello'    # текстовый JSON

## Тесты

| Программа | Фреймворк | Файл |
|---|---|---|
| `gtest_structures_test` | Google Test | `cpp/tests/gtest_test.cpp` |
| `boost_structures_test` | Boost.Test | `cpp/tests/boost_test.cpp` |
| `catch2_structures_test` | Catch2 | `cpp/tests/catch2_test.cpp` |
| `structures_test` | `assert` (старый) | `cpp/tests/structures_test.cpp` |
| `cli_test` | shell | `cpp/tests/cli_test.sh` |
| Go | `testing` + `testify` | `go/structures_test.go`, `go/structures_testify_test.go`, `go/binary_test.go` |

`cpp/tests/cli_scenario.h` - таблица CLI-команд с ожидаемым результатом, её прогоняют
все три фреймворка. Покрытие считается по `cpp/src` без `main.cpp`.

## Что проверено, а что нет

Проверено в песочнице без cmake, Go и самих библиотек:
- ядро C++ компилируется без предупреждений с `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`;
- тесты запускались через упрощённые заглушки макросов gtest/boost/catch2 (в архив не входят):
  Catch2 38, Google Test 22, Boost 13 тестов, все проходят; старый `structures_test` и `cli_test.sh` тоже;
- AddressSanitizer + UBSan: без ошибок и утечек;
- фаззинг загрузчика: 20 000 испорченных файлов, без падений;
- покрытие `cpp/src` по gcov, каждый фреймворк отдельно: gtest 94%, boost 95%, catch2 97%.

Не запускалось (нужно проверить у себя): сборка через CMake с настоящими
Google Test / Boost / Catch2, скрипт `coverage_cpp.sh`, весь Go-код
(`structures_testify_test.go` писался без компилятора, возможны мелкие замечания
`gofmt` или `go vet`).
