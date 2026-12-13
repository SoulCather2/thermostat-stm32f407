# Сборка: make            -> build/thermostat.elf / .hex / .bin
#         make flash      -> прошивка через st-flash (stlink-tools)
#         make test       -> модульные тесты логики термостата на ПК
#         make sim        -> модель объекта + график docs/expected_behavior.png
TARGET  = thermostat
BUILD   = build
PREFIX ?= arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size
HOST_CC ?= gcc

ifeq ($(OS),Windows_NT)
make_dir = if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
run_host = $(subst /,\,$(1)).exe
remove_build = if exist "$(BUILD)" rmdir /s /q "$(BUILD)"
else
make_dir = mkdir -p $(1)
run_host = ./$(1)
remove_build = rm -rf $(BUILD)
endif

SRCS = Core/Src/main.c Core/Src/thermostat.c Core/Src/board.c Core/Src/timers.c \
       Core/Src/adc.c Core/Src/uart.c Core/Src/dht11.c Core/Src/dht11_decode.c \
       Core/Src/system_stm32f4xx.c Core/Src/syscalls.c
ASMS = Startup/startup_stm32f407xx.s

MCU    = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS   = -DSTM32F407xx
INCS   = -ICore/Inc -IDrivers/CMSIS/Include -IDrivers/CMSIS/Device/Include
CFLAGS = $(MCU) $(DEFS) $(INCS) -std=c11 -Og -g2 -gdwarf-4 -Wall -Wextra -ffunction-sections -fdata-sections -MMD -MP
LDFLAGS = $(MCU) -TSTM32F407VGTX_FLASH.ld --specs=nano.specs --specs=nosys.specs \
          -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage \
          -Wl,--no-warn-rwx-segments

OBJS = $(SRCS:%.c=$(BUILD)/%.o) $(ASMS:%.s=$(BUILD)/%.o)

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin

$(BUILD)/Core/Src/%.o: Core/Src/%.c | $(BUILD)/Core/Src
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/Startup/%.o: Startup/%.s | $(BUILD)/Startup
	$(CC) $(MCU) -x assembler-with-cpp -c $< -o $@

$(BUILD) $(BUILD)/Core/Src $(BUILD)/Startup:
	@$(call make_dir,$@)

$(BUILD)/$(TARGET).elf: $(OBJS) STM32F407VGTX_FLASH.ld
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(BUILD)/$(TARGET).bin
	st-flash --reset write $< 0x08000000

test: | $(BUILD)
	$(HOST_CC) -std=c11 -Wall -Wextra -ICore/Inc test/test_thermostat.c Core/Src/thermostat.c -o $(BUILD)/test_thermostat
	$(call run_host,$(BUILD)/test_thermostat)
	$(HOST_CC) -std=c11 -Wall -Wextra -ICore/Inc test/test_dht11.c Core/Src/dht11_decode.c -o $(BUILD)/test_dht11
	$(call run_host,$(BUILD)/test_dht11)

sim: | $(BUILD)
	$(HOST_CC) -std=c11 -Wall -ICore/Inc test/sim_thermostat.c Core/Src/thermostat.c -o $(BUILD)/sim
	$(call run_host,$(BUILD)/sim) > $(BUILD)/sim.csv
	python3 docs/plot_sim.py $(BUILD)/sim.csv docs/expected_behavior.png

clean:
	$(remove_build)

-include $(SRCS:%.c=$(BUILD)/%.d)

.PHONY: all flash test sim clean
