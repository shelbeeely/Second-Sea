CXX ?= g++
CXXFLAGS ?= -std=c++17 -O3 -fopenmp -ffp-contract=off -Wall -Wextra
build/renderer: src/main.cpp src/*.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
