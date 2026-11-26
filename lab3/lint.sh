#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"

if ! command -v go >/dev/null 2>&1; then
  echo "Go не найден" >&2
  exit 1
fi

cd "$ROOT/go"
go mod tidy
if [ -n "$(gofmt -l *.go)" ]; then
  echo "Есть Go-файлы, не отформатированные gofmt:" >&2
  gofmt -l *.go >&2
  exit 1
fi
go vet ./...
if command -v staticcheck >/dev/null 2>&1; then
  staticcheck ./...
fi

cd "$ROOT"

# clang-tidy: из PATH или из Homebrew (brew install llvm ставит его вне PATH)
TIDY="$(command -v clang-tidy || true)"
if [ -z "$TIDY" ] && command -v brew >/dev/null 2>&1; then
  CANDIDATE="$(brew --prefix llvm 2>/dev/null || true)/bin/clang-tidy"
  if [ -x "$CANDIDATE" ]; then TIDY="$CANDIDATE"; fi
fi

if [ -n "$TIDY" ]; then
  echo "clang-tidy: $TIDY"
  if [ "$(uname -s)" = "Darwin" ] && command -v xcrun >/dev/null 2>&1; then
    # на macOS clang-tidy нужно подсказать, где системные заголовки
    "$TIDY" cpp/src/*.cpp -- -std=c++17 -Icpp/include -isysroot "$(xcrun --show-sdk-path)"
  else
    "$TIDY" cpp/src/*.cpp -- -std=c++17 -Icpp/include
  fi
elif command -v clang++ >/dev/null 2>&1; then
  echo "clang-tidy не найден; выполняется проверка Clang с предупреждениями"
  for source in cpp/src/*.cpp; do
    clang++ -fsyntax-only -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Icpp/include "$source"
  done
elif command -v g++ >/dev/null 2>&1; then
  echo "clang-tidy не найден; выполняется проверка GCC с предупреждениями"
  for source in cpp/src/*.cpp; do
    g++ -fsyntax-only -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Icpp/include "$source"
  done
else
  echo "Не найден C++ компилятор для проверки" >&2
  exit 1
fi
