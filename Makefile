# ALTTPR Portable — Portable Makefile (works with or without CMake/system -dev packages)
# SPDX-License-Identifier: GPL-3.0-or-later

CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter
SYSROOT_INC ?= .tools/sysroot/usr/include
MULTIARCH ?= $(shell gcc -dumpmachine 2>/dev/null || echo x86_64-linux-gnu)
SDL_INC ?= $(shell if [ -d "$(SYSROOT_INC)/SDL2" ]; then echo "-I$(SYSROOT_INC) -I$(SYSROOT_INC)/$(MULTIARCH) -I$(SYSROOT_INC)/SDL2"; else echo "-I/usr/include/SDL2"; fi)
SDL_LIBS ?= -l:libSDL2-2.0.so.0 -l:libSDL2_ttf-2.0.so.0

INCLUDES = -Iui/src -Iui/third_party $(SDL_INC)
BUILD_DIR ?= build

CORE_SRCS = \
	ui/src/storage/StorageManager.cpp \
	ui/src/app/AppConfig.cpp \
	ui/src/backend/GeneratorRunner.cpp

UI_SRCS = \
	ui/src/main.cpp \
	ui/src/app/Application.cpp \
	ui/src/render/AlttpTheme.cpp

.PHONY: all ui test clean

all: ui test

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

ui: $(BUILD_DIR)/alttpr-portable

$(BUILD_DIR)/alttpr-portable: $(CORE_SRCS) $(UI_SRCS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(CORE_SRCS) $(UI_SRCS) -o $@ $(SDL_LIBS)

$(BUILD_DIR)/alttpr_ui_tests: $(CORE_SRCS) ui/tests/UnitTests.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -Iui/src -Iui/third_party $(CORE_SRCS) ui/tests/UnitTests.cpp -o $@

test: $(BUILD_DIR)/alttpr_ui_tests
	./$(BUILD_DIR)/alttpr_ui_tests

clean:
	rm -rf $(BUILD_DIR)
