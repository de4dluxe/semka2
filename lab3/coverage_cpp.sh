#!/usr/bin/env bash
# HTML-отчёты покрытия для C++: отдельный отчёт для каждого фреймворка.
#
#   bash coverage_cpp.sh
#   CMAKE_ARGS="-DCMAKE_PREFIX_PATH=$(brew --prefix)" bash coverage_cpp.sh
#   COVERAGE_TOOL=gcovr bash coverage_cpp.sh     # использовать gcovr вместо lcov
#
# Результат: coverage/cpp/<программа>/index.html
# Нужен lcov (genhtml) или gcovr; если их нет, печатается таблица из gcov.
# Скрипт работает и на Linux, и на macOS (в том числе со старым bash 3.2).
set -eu

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD="$ROOT/build-coverage"
OUT="$ROOT/coverage/cpp"
TESTS="gtest_structures_test boost_structures_test catch2_structures_test structures_test"

# shellcheck disable=SC2086
cmake -S "$ROOT/cpp" -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON ${CMAKE_ARGS:-}
cmake --build "$BUILD" -j
mkdir -p "$OUT"

# Если проект собран clang (на macOS это Apple clang), данные покрытия читает
# llvm-cov, а не gcov. Делаем маленькую обёртку, которую понимают lcov и gcovr.
GCOV_TOOL=""
CXX_BIN="$(grep '^CMAKE_CXX_COMPILER:' "$BUILD/CMakeCache.txt" | cut -d= -f2)"
if "$CXX_BIN" --version 2>/dev/null | grep -qi clang; then
    GCOV_TOOL="$BUILD/llvm-gcov.sh"
    if [ "$(uname -s)" = "Darwin" ]; then
        printf '#!/bin/sh\nexec xcrun llvm-cov gcov "$@"\n' > "$GCOV_TOOL"
    else
        printf '#!/bin/sh\nexec llvm-cov gcov "$@"\n' > "$GCOV_TOOL"
    fi
    chmod +x "$GCOV_TOOL"
fi

# lcov 2.x строже проверяет данные, поэтому часть ошибок для него пропускаем
LCOV_IGNORE=""
if command -v lcov >/dev/null 2>&1; then
    LCOV_MAJOR="$(lcov --version | grep -oE '[0-9]+' | head -n 1)"
    if [ "$LCOV_MAJOR" -ge 2 ]; then
        # каждый вид повторён дважды: так lcov 2 не печатает сами предупреждения
        LCOV_IGNORE="mismatch,mismatch,inconsistent,inconsistent,unused,unused,empty,empty,unsupported,unsupported,format,format,negative,negative,gcov,gcov,source,source"
    fi
fi

# Запуск lcov / genhtml с нужными ключами (без массивов: так работает bash 3.2)
run_lcov() {
    if [ -n "$LCOV_IGNORE" ]; then
        "$@" --ignore-errors "$LCOV_IGNORE"
    else
        "$@"
    fi
}

capture() {
    if [ -n "$GCOV_TOOL" ]; then
        run_lcov lcov --capture --directory "$BUILD" --output-file "$1" --quiet --gcov-tool "$GCOV_TOOL"
    else
        run_lcov lcov --capture --directory "$BUILD" --output-file "$1" --quiet
    fi
}

report() {
    name="$1"
    if [ "${COVERAGE_TOOL:-}" != "gcovr" ] && command -v lcov >/dev/null 2>&1 && command -v genhtml >/dev/null 2>&1; then
        capture "$OUT/$name.all.info"
        # оставляем только ядро (cpp/src), без main.cpp
        run_lcov lcov --extract "$OUT/$name.all.info" "$ROOT/cpp/src/*" --output-file "$OUT/$name.src.info" --quiet
        run_lcov lcov --remove "$OUT/$name.src.info" "$ROOT/cpp/src/main.cpp" --output-file "$OUT/$name.info" --quiet
        run_lcov genhtml "$OUT/$name.info" --output-directory "$OUT/$name" --title "$name" --quiet
        run_lcov lcov --summary "$OUT/$name.info" | grep -E "lines|functions" || true
    elif command -v gcovr >/dev/null 2>&1; then
        mkdir -p "$OUT/$name"
        if [ -n "$GCOV_TOOL" ]; then
            gcovr --root "$ROOT/cpp" --object-directory "$BUILD" --gcov-executable "$GCOV_TOOL" \
                  --filter "$ROOT/cpp/src/" --exclude "$ROOT/cpp/src/main.cpp" \
                  --html-details "$OUT/$name/index.html" --print-summary
        else
            gcovr --root "$ROOT/cpp" --object-directory "$BUILD" \
                  --filter "$ROOT/cpp/src/" --exclude "$ROOT/cpp/src/main.cpp" \
                  --html-details "$OUT/$name/index.html" --print-summary
        fi
    else
        echo "lcov и gcovr не найдены, HTML не создан. Установите один из них:"
        echo "  macOS: brew install lcov    или    pip3 install gcovr"
    fi
}

for t in $TESTS; do
    exe="$BUILD/$t"
    if [ ! -x "$exe" ]; then
        echo "== $t: не собран (нет библиотеки?), пропускаю"
        continue
    fi
    echo "== $t"
    find "$BUILD" -name '*.gcda' -delete        # каждый фреймворк считаем с нуля
    "$exe" > /dev/null
    report "$t"
done

echo
echo "Отчёты: $OUT/<программа>/index.html"
