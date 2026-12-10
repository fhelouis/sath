# FCP SATH
#   make          build/sath (riga di comando)
#   make test     prove del motore
#   make clean

UNAME := $(shell uname)
ifeq ($(UNAME),Darwin)
ARCHS ?= -arch arm64 -arch x86_64
MINOS ?= -mmacosx-version-min=11.0
endif

CXX      ?= clang++
CXXFLAGS := $(ARCHS) $(MINOS) -O2 -Wall -Wextra -std=c++17 -Iengine/include
BUILD    := build

ENGINE_SRC := $(wildcard engine/src/*.cpp)
ENGINE_HDR := $(wildcard engine/include/sath/*.h)

.PHONY: all test clean presets

all: presets $(BUILD)/sath

# preset di fabbrica: presets.json -> engine/include/sath/Presets.h e ui/presets-data.js
presets: engine/include/sath/Presets.h ui/presets-data.js
engine/include/sath/Presets.h ui/presets-data.js: presets.json tools/gen-presets.py engine/src/Sath.cpp
	python3 -I tools/gen-presets.py

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/sath: tools/sath.cpp $(ENGINE_SRC) $(ENGINE_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tools/sath.cpp $(ENGINE_SRC)

$(BUILD)/sath_test: tests/sath_test.cpp $(ENGINE_SRC) $(ENGINE_HDR) | $(BUILD)
	$(CXX) $(CXXFLAGS) -o $@ tests/sath_test.cpp $(ENGINE_SRC)

test: presets $(BUILD)/sath_test
	./$(BUILD)/sath_test

clean:
	rm -rf $(BUILD)

include plugin/plugin.mk
