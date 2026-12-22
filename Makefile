CXX ?= g++
CXXFLAGS ?= -std=c++17 -O3 -fopenmp -ffp-contract=off -Wall -Wextra
build/renderer: src/main.cpp src/*.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: bake movie preview test verify sheet
bake:
	python3 film.py bake

movie:
	python3 film.py movie

preview:
	python3 film.py movie --width 960 -o build/preview.mp4

test: bake
	$(CXX) $(CXXFLAGS) -Isrc tests/blocking.cpp -o build/blocking
	build/blocking
	$(CXX) $(CXXFLAGS) -Isrc tests/lighthouse.cpp -o build/lighthouse
	build/lighthouse
	python3 -m unittest discover -s tests -v

verify:
	python3 review.py verify

sheet: movie
	python3 review.py sheet

.PHONY: inspector
inspector: bake
	python3 inspect_film.py
