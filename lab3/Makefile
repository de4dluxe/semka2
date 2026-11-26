# Лабораторная №3. Основные команды.
#   make cpp          сборка и все C++ тесты
#   make cpp-coverage HTML-отчёты покрытия C++ (coverage/cpp/...)
#   make cpp-bench    бенчмарк C++
#   make go           тесты Go
#   make go-coverage  HTML-отчёт покрытия Go (coverage/go/coverage.html)
#   make lint         линтеры для Go и C++
CMAKE_ARGS ?=

.PHONY: all cpp cpp-coverage cpp-bench go go-coverage lint clean

all: cpp go

cpp:
	cmake -S cpp -B build $(CMAKE_ARGS)
	cmake --build build -j
	ctest --test-dir build --output-on-failure

cpp-coverage:
	CMAKE_ARGS="$(CMAKE_ARGS)" bash coverage_cpp.sh

cpp-bench: cpp
	./build/structures_benchmark

go:
	cd go && go mod tidy && go test ./...

go-coverage:
	COVERAGE_DIR="$(CURDIR)/coverage/go" sh go/test.sh

lint:
	bash lint.sh

clean:
	rm -rf build build-coverage coverage
