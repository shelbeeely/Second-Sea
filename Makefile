CXX ?= g++
# Eight-lane code needs AVX2 to run at full speed. Use it where this machine and
# compiler both have it. The pixels are the same either way. Override with ARCH=
ARCH ?= $(shell grep -qE '\bfma\b.*\bavx2\b.*\bbmi2\b' /proc/cpuinfo 2>/dev/null && \
	$(CXX) -march=x86-64-v3 -E -x c++ /dev/null >/dev/null 2>&1 && echo -march=x86-64-v3)
CXXFLAGS ?= -std=c++17 -O3 -fopenmp -ffp-contract=off -Wall -Wextra -Wno-psabi
build/renderer: src/main.cpp src/*.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(ARCH) $< -o $@

.PHONY: bake movie preview test verify sheet
bake:
	python3 film.py bake

movie:
	python3 film.py movie

preview:
	python3 film.py movie --width 960 -o build/preview.mp4

# The parts do not depend on each other: `make -j4 test` runs them side by side.
CHECKS = glow blocking lighthouse lanes sign descent bottle storm grade
.PHONY: unit $(CHECKS:%=check-%)
test: unit $(CHECKS:%=check-%)

$(CHECKS:%=check-%): check-%: tests/%.cpp src/*.h | bake
	$(CXX) $(CXXFLAGS) $(ARCH) -Isrc $< -o build/$*
	build/$*

# How bright every scene is for the TV and the phone, against its target, and what to set in
# src/grade.h to meet it. WIDTH=1920 is slower and nearer to the finished films.
.PHONY: targets
targets: tests/grade.cpp src/*.h src/main.cpp | bake
	$(CXX) $(CXXFLAGS) $(ARCH) -Isrc $< -o build/grade
	build/grade targets $(or $(WIDTH),960)

unit: | bake
	python3 -m unittest discover -s tests -v

verify:
	python3 review.py verify

sheet: movie
	python3 review.py sheet

.PHONY: inspector
inspector: bake
	python3 inspect_film.py
