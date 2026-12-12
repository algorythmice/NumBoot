CXX = clang++
CC = clang
OBJCOPY = llvm-objcopy
DFU_UTIL = dfu-util

MODE ?= test
ifeq ($(MODE),prod)
  FLASH_ORIGIN ?= 0x90000000
  SLOT_A_ADDR  ?= 0x90020000u
  SLOT_B_ADDR  ?= 0x90400000u
  BUILD_DIR    ?= build/prod_slota
else
  FLASH_ORIGIN ?= 0x90400000
  SLOT_A_ADDR  ?= 0x90000000u
  SLOT_B_ADDR  ?= 0x90400000u
  BUILD_DIR    ?= build/test_slotb
endif

TARGET = num_boot
ELF = $(BUILD_DIR)/$(TARGET).elf
BIN = $(BUILD_DIR)/$(TARGET).bin
CONFIG_STAMP = $(BUILD_DIR)/.config

SRCS_C   = ab_selector.c ab_ui.c ab_screen.c
SRCS_CPP = startup.cpp display.cpp keyboard_n0120.cpp ab_numworks_port.cpp flash_internal_diag.cpp main.cpp

OBJS_C   = $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS_C))
OBJS_CPP = $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SRCS_CPP))
OBJS     = $(OBJS_C) $(OBJS_CPP)

COMMON_FLAGS = -target arm-none-eabi -mcpu=cortex-m7 -mthumb -mfloat-abi=soft \
               -Os -ffreestanding -I. \
               -DSLOT_A_BASE=$(SLOT_A_ADDR) -DSLOT_B_BASE=$(SLOT_B_ADDR)

CFLAGS   = $(COMMON_FLAGS) -std=c11 -Wall -Wextra
CXXFLAGS = $(COMMON_FLAGS) -std=c++17 -fno-exceptions -fno-rtti -fno-unwind-tables -Wall -Wextra
LDFLAGS  = -fuse-ld=lld -nostdlib -T linker.ld -Wl,--defsym=FLASH_ORIGIN=$(FLASH_ORIGIN) -Wl,--gc-sections

CONFIG_STR = "$(MODE):$(FLASH_ORIGIN):$(SLOT_A_ADDR):$(SLOT_B_ADDR)"

.PHONY: all clean test-slotb prod-slota FORCE

all: $(BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(CONFIG_STAMP): FORCE | $(BUILD_DIR)
	@echo $(CONFIG_STR) | cmp -s - $@ || echo $(CONFIG_STR) > $@

$(BUILD_DIR)/%.o: %.c $(CONFIG_STAMP) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.cpp $(CONFIG_STAMP) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ELF): $(OBJS) linker.ld $(CONFIG_STAMP)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(OBJS) -o $@

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

test-slotb:
	$(MAKE) MODE=test
	$(DFU_UTIL) -a 0 -s 0x90400000:force -D build/test_slotb/$(TARGET).bin

prod-slota:
	$(MAKE) MODE=prod
	$(DFU_UTIL) -a 0 -s 0x90000000:force -D build/prod_slota/$(TARGET).bin

clean:
	rm -rf build