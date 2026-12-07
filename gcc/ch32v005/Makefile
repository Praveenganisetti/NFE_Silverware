TARGET = ch32v005
BUILD_DIR = build

TOOLCHAIN = /home/praveen/kerneLab/toolchains/mrs-v240/MRS_Toolchain_Linux_X64_V240/Toolchain/RISC-V Embedded GCC15/bin
CC = "$(TOOLCHAIN)/riscv32-wch-elf-gcc"
CXX = "$(TOOLCHAIN)/riscv32-wch-elf-g++"
CP = "$(TOOLCHAIN)/riscv32-wch-elf-objcopy"
OD = "$(TOOLCHAIN)/riscv32-wch-elf-objdump"
SZ = "$(TOOLCHAIN)/riscv32-wch-elf-size"
OPENOCD = /home/praveen/kerneLab/toolchains/mrs-v240/MRS_Toolchain_Linux_X64_V240/OpenOCD/OpenOCD/bin/openocd
OCD_CFG = ../../tools/ch32v005.cfg

SPL_DIR = ../../Libraries/RISC-V/CH32V002_004_005_006_007
SRC_DIR = ../../Silverware/src

COMMON_SRC = $(wildcard $(SRC_DIR)/common/*.c)
TARGET_SRC = $(wildcard $(SRC_DIR)/CH32V005/*.c)
FILTER_SRC = $(SRC_DIR)/common/filter.cpp
SPL_SRC = $(wildcard $(SPL_DIR)/Peripheral/src/*.c) \
	$(SPL_DIR)/Core/core_riscv.c \
	$(SPL_DIR)/User/system_ch32v00X.c \
	$(SPL_DIR)/Startup/startup_ch32v00X.S

DEFS = -DUSE_STDPERIPH_DRIVER -DCH32V005 -DDISABLE_OVERCLOCK

CFLAGS = -march=rv32ec_zmmul -mabi=ilp32e -Os -g \
	-ffunction-sections -fdata-sections -fno-common \
	-msmall-data-limit=0 -msave-restore -fsingle-precision-constant \
	-nostartfiles -Wl,--gc-sections \
	-I$(SRC_DIR) -I$(SRC_DIR)/common -I$(SRC_DIR)/CH32V005 \
	-I$(SPL_DIR)/Core -I$(SPL_DIR)/Peripheral/inc -I$(SPL_DIR)/User \
	-Wl,-T,link.ld,-Map,$(BUILD_DIR)/$(TARGET).map

.PHONY: all clean flash

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/filter.o: $(FILTER_SRC) | $(BUILD_DIR)
	$(CXX) $(DEFS) $(CFLAGS) -fno-exceptions -fno-rtti -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(COMMON_SRC) $(TARGET_SRC) $(FILTER_SRC) $(SPL_SRC) $(BUILD_DIR)/filter.o link.ld | $(BUILD_DIR)
	$(CC) $(DEFS) $(CFLAGS) $(COMMON_SRC) $(TARGET_SRC) $(SPL_SRC) $(BUILD_DIR)/filter.o -lm -o $@
	$(SZ) $@

$(BUILD_DIR)/$(TARGET).hex: $(BUILD_DIR)/$(TARGET).elf
	$(CP) -O ihex $< $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(CP) -O binary $< $@

flash: $(BUILD_DIR)/$(TARGET).elf
	$(OPENOCD) -f $(OCD_CFG) -c "program $< verify reset exit"

clean:
	rm -rf $(BUILD_DIR)
