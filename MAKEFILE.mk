# Compiler and Tool Definitions:
HC          := hc
OS_LINKER   := hideo-ld
EMULATOR    := hideo-vm
WATCHDOG    := ./scripts/keepalive.sh

# Project Directories and Files:
SRC_DIR     := src
BUILD_DIR   := build
TARGET_OS   := $(BUILD_DIR)/hideoOS.os

# Source Files (H language source files):
H_SRCS      := $(wildcard $(SRC_DIR)/*.h)
OBJ_FILES   := $(patsubst $(SRC_DIR)/%.h, $(BUILD_DIR)/%.ho, $(H_SRCS))

# Flags:
HC_FLAGS    := --target=hideo-core --opt=2 --fault-recover
LD_FLAGS    := --format=os-image --entry=_hideo_boot

.PHONY: all build run keep-alive clean verify

# Default target:
all: build

# Build the final .os image:
build: $(TARGET_OS)

$(TARGET_OS): $(OBJ_FILES)
	@echo "[LD] Linking objects into $(TARGET_OS)..."
	$(OS_LINKER) $(LD_FLAGS) $(OBJ_FILES) -o $@
	@echo "[OK] $(TARGET_OS) built successfully."

# Compile .h source files into .ho object files:
$(BUILD_DIR)/%.ho: $(SRC_DIR)/%.h | $(BUILD_DIR)
	@echo "[HC] Compiling $< -> $@..."
	$(HC) $(HC_FLAGS) -c $< -o $@

# Create build directory if it doesn't exist
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Verify the integrity of the .os file header and checksums
verify: $(TARGET_OS)
	@echo "[VERIFY] Checking $(TARGET_OS) image integrity..."
	@$(EMULATOR) --verify-image $(TARGET_OS)

# Run hideoOS once
run: verify
	@echo "[BOOT] Starting hideoOS..."
	$(EMULATOR) --image $(TARGET_OS)

# Keep hideoOS running continuously (auto-restarts on exit or crash)
keep-alive: verify
	@echo "[WATCHDOG] Starting hideoOS in persistent mode (Press Ctrl+C to stop)..."
	@while true; do \
		$(EMULATOR) --image $(TARGET_OS) --auto-recover; \
		EXIT_CODE=$$?; \
		echo "[WARN] hideoOS exited with code $$EXIT_CODE. Rebooting in 2 seconds..."; \
		sleep 2; \
	done

# Clean build artifacts
clean:
	@echo "[CLEAN] Removing build directory..."
	@rm -rf $(BUILD_DIR)
  
