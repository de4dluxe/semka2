#!/bin/sh
# Тесты Go, HTML-отчёт покрытия и бенчмарки.
# При первом запуске нужен интернет: go mod tidy скачивает testify.
set -e
cd "$(dirname "$0")"
OUT_DIR="${COVERAGE_DIR:-$(pwd)/../coverage/go}"
mkdir -p "$OUT_DIR"
go mod tidy
go test ./...
go test -coverprofile="$OUT_DIR/coverage.out" ./...
go tool cover -func="$OUT_DIR/coverage.out" | tail -n 1
go tool cover -html="$OUT_DIR/coverage.out" -o "$OUT_DIR/coverage.html"
go test -bench=. -run '^$' -benchtime=100ms ./...
echo "HTML-отчёт покрытия: $OUT_DIR/coverage.html"
