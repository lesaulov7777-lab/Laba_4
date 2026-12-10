CXX = c++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread

all: build/lab4
build/lab4: src/main.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
run: all
	./build/lab4
build/unit: tests/unit.cpp src/main.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) tests/unit.cpp -o $@
test: all build/unit
	./build/unit
	python3 tests/test.py
clean:
	rm -rf build
.PHONY: all run test clean
