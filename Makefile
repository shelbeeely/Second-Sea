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
bake: director
	python3 film.py bake

movie:
	python3 film.py movie

preview:
	python3 film.py movie --width 960 -o build/preview.mp4

# Does it still fit together? Half a minute, and nothing is written. agents.py asks this before it lands.
.PHONY: syntax syntax-director syntax-src
syntax:
	@$(MAKE) -s -j2 syntax-director syntax-src
syntax-director syntax-src: syntax-%:
	@$(CXX) $(CXXFLAGS) $(ARCH) -pthread -Isrc -fsyntax-only $*/main.cpp

# The parts do not depend on each other: `make -j4 test` runs them side by side.
CHECKS = mounts glow blocking lighthouse lanes sign descent storm scatter bubble breach debris fuel water cabin
.PHONY: unit $(CHECKS:%=check-%)
test: unit $(CHECKS:%=check-%) check-jack

$(CHECKS:%=check-%): check-%: tests/%.cpp src/*.h | bake
	$(CXX) $(CXXFLAGS) $(ARCH) -Isrc $< -o build/$*
	build/$*

unit: director | bake
	python3 -m unittest discover -s tests -v

verify:
	python3 review.py verify

sheet: movie
	python3 review.py sheet

.PHONY: inspector
inspector: bake
	python3 inspect_film.py

# Optional city toolchain. The trailer build has no JSON dependency.
JSON_INCLUDE ?= $(shell python3 -c 'import nlohmann_json; print(nlohmann_json.get_include())' 2>/dev/null)
.PHONY: director test-director
director: build/director
build/port.inc: director/exterior.py
	mkdir -p build
	python3 $< > $@.tmp && mv $@.tmp $@

build/director: director/main.cpp director/*.hpp src/*.h build/port.inc
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(ARCH) -pthread -Isrc $(if $(JSON_INCLUDE),-I$(JSON_INCLUDE)) $< -o $@
test-director: director
	python3 director/check.py

.PHONY: test-director-film
test-director-film: director bake
	python3 director/check_film.py

TRAILER_WIDTH ?= 1920
.PHONY: trailer
trailer:
	python3 film.py movie --width $(TRAILER_WIDTH) -o build/The-Second-Sea.mp4

.PHONY: check-jack
check-jack:
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(ARCH) -Isrc tests/jack.cpp -o build/jack
	build/jack

# The ten people of src/wardrobe.h by themselves: how their cloth, eyes and hands move, and what they put on. After `python3 assets/unpack.py --wardrobe`.
.PHONY: check-wardrobe fitting
check-wardrobe:
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(ARCH) -Isrc tests/wardrobe.cpp -o build/wardrobe
	build/wardrobe
# In a studio, to look at. How to ask for a picture: src/fitting.cpp.
fitting: build/fitting
build/fitting: src/fitting.cpp src/*.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(ARCH) -Isrc $< -o $@
