# Compiler and flags for host build
HOST_CXX := g++
HOST_CXXFLAGS := -g -O2 -std=c++17 -pthread -Wall -Wextra -Wpedantic -Iinclude -DSPDLOG_LEVEL=\"info\"
HOST_LDLIBS := -L/usr/local/lib -lboost_system -lboost_program_options -lpthread -lasound -lfmt -lspdlog

# Compiler and flags for debug build
DEBUG_CXX := g++
DEBUG_CXXFLAGS := -g -O0 -std=c++17 -pthread -Wall -Wextra -Wpedantic -Iinclude -DSPDLOG_LEVEL=\"trace\" -DDEBUG
DEBUG_LDLIBS := -L/usr/local/lib -lboost_system -lboost_program_options -lpthread -lasound -lfmt -lspdlog

# Compiler and flags for target (ARM64) build
TARGET_CXX := arm-linux-gnueabihf-g++
TARGET_CXXFLAGS := -O2 -std=c++17 --sysroot ~/Git-projects/sysrootU20 -Wno-psabi -Wformat -Iinclude -DSPDLOG_LEVEL=\"info\"
TARGET_LDFLAGS := -static
TARGET_LDLIBS := -L/usr/local/lib -lboost_system -lboost_program_options -lpthread -lasound -lfmt -lspdlog

# Output directories for build artifacts
HOST_BUILD_DIR := build/host
DEBUG_BUILD_DIR := build/debug
TARGET_BUILD_DIR := build/target
HOST_OBJ_DIR := $(HOST_BUILD_DIR)/obj
DEBUG_OBJ_DIR := $(DEBUG_BUILD_DIR)/obj
TARGET_OBJ_DIR := $(TARGET_BUILD_DIR)/obj

# Source files
SRC := $(shell find . -type f -name '*.cpp' -not -path './build/*' -printf '%P\n')
VPATH := .:src

# Object files for host, debug and target
HOST_OBJ := $(patsubst %.cpp,$(HOST_OBJ_DIR)/%.o,$(notdir $(SRC)))
DEBUG_OBJ := $(patsubst %.cpp,$(DEBUG_OBJ_DIR)/%.o,$(notdir $(SRC)))
TARGET_OBJ := $(patsubst %.cpp,$(TARGET_OBJ_DIR)/%.o,$(notdir $(SRC)))

# Final binaries
HOST_BIN := $(HOST_BUILD_DIR)/alsa_wav_player
DEBUG_BIN := $(DEBUG_BUILD_DIR)/alsa_wav_player_debug
TARGET_BIN := $(TARGET_BUILD_DIR)/alsa_wav_player

# Default target
all: host

# Host build
host: $(HOST_BIN)
$(HOST_BIN): $(HOST_OBJ)
	@mkdir -p $(dir $@)
	$(HOST_CXX) $(HOST_CXXFLAGS) -o $@ $^ $(HOST_LDLIBS)

$(HOST_OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(HOST_CXX) $(HOST_CXXFLAGS) -c $< -o $@

# Debug build
debug: $(DEBUG_BIN)
$(DEBUG_BIN): $(DEBUG_OBJ)
	@mkdir -p $(dir $@)
	$(DEBUG_CXX) $(DEBUG_CXXFLAGS) -o $@ $^ $(DEBUG_LDLIBS)

$(DEBUG_OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(DEBUG_CXX) $(DEBUG_CXXFLAGS) -c $< -o $@

# Target (ARM64) build with static linking
target: $(TARGET_BIN)
$(TARGET_BIN): $(TARGET_OBJ)
	@mkdir -p $(dir $@)
	$(TARGET_CXX) $(TARGET_CXXFLAGS) $(TARGET_LDFLAGS) -o $@ $^ $(TARGET_LDLIBS)

$(TARGET_OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(TARGET_CXX) $(TARGET_CXXFLAGS) -c $< -o $@

# Run the host binary
run: $(HOST_BIN)
	./$(HOST_BIN)

# Run debug binary
run-debug: $(DEBUG_BIN)
	./$(DEBUG_BIN)

# Clean all build directories
clean:
	rm -rf $(HOST_BUILD_DIR) $(DEBUG_BUILD_DIR) $(TARGET_BUILD_DIR)

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install -y build-essential libasound2-dev libboost-all-dev libspdlog-dev libfmt-dev

# Show help
help:
	@echo "Available targets:"
	@echo "  all        - Build optimized host binary (default)"
	@echo "  host       - Build optimized host binary"
	@echo "  debug      - Build debug binary with full logging"
	@echo "  target     - Build ARM64 target binary"
	@echo "  run        - Build and run host binary"
	@echo "  run-debug  - Build and run debug binary"
	@echo "  clean      - Clean all build directories"
	@echo "  install-deps - Install required dependencies"
	@echo "  help       - Show this help message"

.PHONY: all host debug target clean run run-debug install-deps help