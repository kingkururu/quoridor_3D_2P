# ---------------------------------------------------------------------------
# 3D Quoridor 2P
#
#   make          build the game (./sfml_game)
#   make run      build and run the game (run from the repository root so the
#                 relative asset/config paths resolve)
#   make test     build and run the unit tests (no window needed)
#   make clean    remove build output
# ---------------------------------------------------------------------------

# clang++ unless the user picked a compiler (e.g. `make CXX=g++`)
ifeq ($(origin CXX),default)
CXX := clang++
endif

UNAME_S := $(shell uname -s)

# ---- dependencies ---------------------------------------------------------
# macOS: Homebrew (sfml@2 is keg-only, so its paths are given explicitly).
# Linux / others: pkg-config.
ifeq ($(UNAME_S),Darwin)
HOMEBREW_PREFIX ?= $(shell brew --prefix 2>/dev/null || echo /opt/homebrew)
SFML_PREFIX     ?= $(HOMEBREW_PREFIX)/opt/sfml@2
DEP_CXXFLAGS := -I$(SFML_PREFIX)/include -I$(HOMEBREW_PREFIX)/include
DEP_LDFLAGS  := -L$(SFML_PREFIX)/lib -L$(HOMEBREW_PREFIX)/lib -Wl,-rpath,$(SFML_PREFIX)/lib \
                -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio \
                -lspdlog -lfmt -lyaml-cpp
LOG_CXXFLAGS := -I$(HOMEBREW_PREFIX)/include
LOG_LDFLAGS  := -L$(HOMEBREW_PREFIX)/lib -lspdlog -lfmt
else
PKGS := sfml-graphics sfml-window sfml-system sfml-audio spdlog fmt yaml-cpp
DEP_CXXFLAGS := $(shell pkg-config --cflags $(PKGS))
DEP_LDFLAGS  := $(shell pkg-config --libs $(PKGS))
LOG_CXXFLAGS := $(shell pkg-config --cflags spdlog fmt)
LOG_LDFLAGS  := $(shell pkg-config --libs spdlog fmt) -pthread
endif

# ---- project --------------------------------------------------------------
INCLUDE_DIRS := src src/game src/game/globals src/game/core src/game/physics \
                src/game/camera src/game/utils src/game/scenes src/game/rules \
                assets/sprites assets/fonts assets/sound assets/tiles \
                libs/logging network
INCLUDES := $(addprefix -I,$(INCLUDE_DIRS))

CXXFLAGS := -std=c++17 -Wall -Wextra -g -MMD -MP $(INCLUDES)

BUILD_DIR := build
TARGET    := sfml_game
TEST_TARGET := $(BUILD_DIR)/unit_tests

SRC := $(wildcard src/*.cpp src/game/*/*.cpp assets/*/*.cpp libs/logging/*.cpp network/*.cpp)
OBJ := $(SRC:%.cpp=$(BUILD_DIR)/%.o)

# The unit tests only use the modules that do not need SFML or a window.
TEST_SRC := $(wildcard tests/*.cpp) src/game/rules/rules.cpp \
            network/network.cpp network/protocol.cpp libs/logging/log.cpp
TEST_OBJ := $(TEST_SRC:%.cpp=$(BUILD_DIR)/test/%.o)

.PHONY: all run test clean install_deps

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(DEP_LDFLAGS)

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DEP_CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

$(TEST_TARGET): $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LOG_LDFLAGS)

$(BUILD_DIR)/test/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(LOG_CXXFLAGS) -c $< -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

# macOS convenience target
install_deps:
	@brew list spdlog   >/dev/null 2>&1 || brew install spdlog
	@brew list fmt      >/dev/null 2>&1 || brew install fmt
	@brew list sfml@2   >/dev/null 2>&1 || brew install sfml@2
	@brew list yaml-cpp >/dev/null 2>&1 || brew install yaml-cpp

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d)
