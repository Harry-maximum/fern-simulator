CXX ?= c++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -Wpedantic -ffp-contract=off
PYTHON ?= python3
GODOT ?= godot
BLENDER ?= blender
HEADERS := $(wildcard core/*.hpp)
.PHONY: all sample view test render check-viewer check-contact glb
all: build/fern
build/fern: core/main.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -Icore $< -o $@
build/checks: tests/checks.cpp $(HEADERS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) -Icore $< -o $@
test: build/fern build/checks
	./build/checks
	$(PYTHON) tests/integration.py
	$(PYTHON) tests/evidence.py
sample: build/fern
	./build/fern --detail 3 --out build/sample
view: build/fern
	"$(GODOT)" --path client
check-viewer: build/fern
	"$(GODOT)" --headless --path client -- --test
glb: sample
	$(PYTHON) art/export.py build/sample build/studio/Iron-Throne.glb
check-contact: build/fern
	"$(BLENDER)" -b --factory-startup -t 6 --python-exit-code 1 --python tests/contact.py -- --suite
render: sample
	"$(BLENDER)" -b --factory-startup -t 8 --python-exit-code 1 --python art/studio.py -- build/sample build/studio
