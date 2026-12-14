CXX = c++
CXXFLAGS = -std=c++20 -O2 -Wall -Wextra -Wpedantic -pthread

SOURCES = src/input.cpp src/race.cpp src/employees.cpp src/banker.cpp
HEADERS = src/common.h

all: build/lab4
build/lab4: src/main.cpp $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp $(SOURCES) -o $@
run: all
	./build/lab4
build/unit: tests/unit.cpp $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) tests/unit.cpp $(SOURCES) -o $@
test: all build/unit
	./build/unit
	python3 tests/test.py
clean:
	rm -rf build
.PHONY: all run test clean
