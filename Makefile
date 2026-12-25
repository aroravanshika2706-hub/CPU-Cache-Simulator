CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic

all: cachesim

cachesim: src/main.cpp src/cache.cpp src/cache.hpp
	$(CXX) $(CXXFLAGS) src/main.cpp src/cache.cpp -o $@

test: tests/test_cache.cpp src/cache.cpp src/cache.hpp
	$(CXX) $(CXXFLAGS) tests/test_cache.cpp src/cache.cpp -o run_tests
	./run_tests

traces:
	python3 scripts/gen_traces.py

clean:
	rm -f cachesim run_tests

.PHONY: all test traces clean
