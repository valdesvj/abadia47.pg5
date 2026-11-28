######################################
# ABADIA47 - La Abadía del Crimen for the SwissMicros DM42n (DMCP5 native program, .pg5)
# Based on the SwissMicros DMCP5_SDK Makefile (BSD-3), as GB47, ZX47, HP47, Chess 47 and NAV47
######################################
# make                 build/ABADIA47.pg5 (loads on DMCP5 3.57 and later: interface 3.17)
# make test            the PC tests (dsk.c, frases.c, the doors and objects, the whole game loop); with your own game: make test DSK=~/abadia.dsk
#                      or, for the AMSDOS files ABADIA0-8.BIN: make test BIN=~/abadia
# make sim             the PC simulator (build/sim/sim); make shots DSK=~/abadia.dsk: its screens -> build/sim/run/*.png
# make zip             build/ABADIA47-$(VERSION).zip for the GitHub release (never with the game's disk)

BUILD_DIR = build
PYTHON ?= python3

CC      = arm-none-eabi-gcc
AS      = arm-none-eabi-gcc -x assembler-with-cpp
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

# the DMCP5 interface the .pg5 asks for: 17 loads on DMCP5 3.57 and later;
# 18 (DMCP5 3.58) only for the serial console, later in the emulators: make IFC=18
IFC ?= 17
C_DEFS   = -D__weak="__attribute__((weak))" -D__packed="__attribute__((__packed__))" -DPLATFORM_IFC_VER=$(IFC)
CPUFLAGS = -mthumb -march=armv7e-m -mfloat-abi=hard -mfpu=fpv4-sp-d16
LDSCRIPT = stm32_program.ld

all: $(BUILD_DIR)/ABADIA47.pg5

# ------------------------------------------------------------------ ABADIA47
TARGET     = ABADIA47
C_SOURCES  = dmcp/sys/pgm_syscalls.c src/main.c src/dsk.c src/frases.c src/cpc.c src/screen.c src/plat.c src/engine/pergamino.c src/engine/generador.c src/engine/motor.c src/engine/sprites.c src/engine/personaje.c src/engine/entidades.c src/engine/buscador.c src/engine/monjes.c src/engine/logica.c src/engine/marcador.c src/engine/juego.c
ASM_SOURCES = dmcp/startup_pgm.s
OBJ_DIR    = $(BUILD_DIR)/obj
CFLAGS     = -std=gnu11 $(CPUFLAGS) $(C_DEFS) -Idmcp -Isrc -Wall -fdata-sections \
             -ffunction-sections -O2 -g -MD -MP -MF $(OBJ_DIR)/$(@F).d
LDFLAGS    = $(CPUFLAGS) -T$(LDSCRIPT) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections \
             -Wl,--wrap=_malloc_r -g
OBJECTS    = $(addprefix $(OBJ_DIR)/,$(notdir $(C_SOURCES:.c=.o))) $(addprefix $(OBJ_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

$(OBJ_DIR)/%.o: %.c Makefile | $(OBJ_DIR)
	$(CC) -c $(CFLAGS) $< -o $@
$(OBJ_DIR)/%.o: %.s Makefile | $(OBJ_DIR)
	$(AS) -c $(CFLAGS) $< -o $@
$(OBJ_DIR):
	mkdir -p $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

# QSPI CRC is compiled into the program header: if it changes, rebuild once.
$(BUILD_DIR)/$(TARGET).pg5: $(BUILD_DIR)/$(TARGET).elf tools/pg5tool.py
	$(OBJCOPY) --remove-section .qspi -O binary $< $(BUILD_DIR)/$(TARGET)_flash.bin
	$(OBJCOPY) --only-section   .qspi -O binary $< $(BUILD_DIR)/$(TARGET)_qspi.bin
	@if ! $(PYTHON) tools/pg5tool.py qspi $(BUILD_DIR)/$(TARGET)_qspi.bin src/qspi_crc.h; then \
	   rm -f $(OBJ_DIR)/pgm_syscalls.o $<; $(MAKE) --no-print-directory $@; exit $$?; fi
	$(PYTHON) tools/pg5tool.py pg5 $(BUILD_DIR)/$(TARGET)_flash.bin $@
	$(SIZE) $<

VERSION = $(shell sed -n 's/.*PROGRAM_VERSION *"\(.*\)".*/\1/p' src/main.h)
zip: $(BUILD_DIR)/ABADIA47.pg5
	rm -rf $(BUILD_DIR)/zip && mkdir -p $(BUILD_DIR)/zip/ABADIA47-$(VERSION)
	cp $(BUILD_DIR)/ABADIA47.pg5 README.md LICENSE LICENSE.MIT NOTICE AI_ASSISTANCE.md $(BUILD_DIR)/zip/ABADIA47-$(VERSION)/
	cd $(BUILD_DIR)/zip && $(PYTHON) -c "import shutil; shutil.make_archive('../ABADIA47-$(VERSION)', 'zip', '.', 'ABADIA47-$(VERSION)')"
	@echo "-> $(BUILD_DIR)/ABADIA47-$(VERSION).zip"

# ------------------------------------------------------------------ PC tests, simulator
T = $(BUILD_DIR)/test
ENGINE = $(addprefix src/engine/,pergamino.c generador.c motor.c sprites.c personaje.c entidades.c buscador.c \
           monjes.c logica.c marcador.c juego.c)
DSK ?=
BIN ?=
test:
	mkdir -p $(T)
	gcc -std=gnu11 -O2 -Wall -Wextra -Isrc -o $(T)/abtest test/abtest.c src/dsk.c src/frases.c
	cd $(T) && ./abtest "$(if $(DSK),$(abspath $(DSK)))" "$(if $(BIN),$(abspath $(BIN)))"
	gcc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover -Isrc -Isrc/engine \
	    -o $(T)/enttest test/enttest.c src/cpc.c src/frases.c $(ENGINE)
	$(T)/enttest
	gcc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover -Isrc -Isrc/engine \
	    -o $(T)/gametest test/gametest.c src/cpc.c src/frases.c src/dsk.c $(ENGINE)
	$(T)/gametest "$(if $(DSK),$(abspath $(DSK)))"

S = $(BUILD_DIR)/sim
sim:
	mkdir -p $(S)
	gcc -std=gnu11 -O2 -w '-D__packed=__attribute__((__packed__))' '-D__weak=__attribute__((weak))' -DABADIA47_SIM \
	    -Itest/sim -Isrc -Isrc/engine -o $(S)/sim test/sim/absim.c src/main.c src/dsk.c src/frases.c src/cpc.c src/screen.c src/plat.c src/engine/pergamino.c src/engine/generador.c src/engine/motor.c src/engine/sprites.c src/engine/personaje.c src/engine/entidades.c src/engine/buscador.c src/engine/monjes.c src/engine/logica.c src/engine/marcador.c src/engine/juego.c

# the screens: no disk, and (with DSK=) the disk check, a phrase, and the game: title, manuscript, the start, a
# walk, the abbot 20 s later, the pause
shots: sim
	rm -rf $(S)/run && mkdir -p $(S)/run/simdisk/ABADIA47
	cd $(S)/run && mv simdisk simdisk.x && mkdir simdisk && ../sim WAIT:200 SNAP:nodisk EXIT; rm -rf simdisk && mv simdisk.x simdisk
	$(PYTHON) test/sim/render.py $(S)/run/nodisk $(S)/run/nodisk.png
	@if [ -n "$(DSK)" ]; then cp "$(DSK)" $(S)/run/simdisk/ABADIA47/ABADIA.DSK && \
	  cd $(S)/run && ../sim WAIT:200 SNAP:disk DOWN WAIT:100 SNAP:frase2 EXIT && \
	  ../sim WAIT:200 F2 WAIT:1500 SNAP:play_title ENTER WAIT:4000 SNAP:play_manuscript ENTER WAIT:3000 \
	    SNAP:play_start 8 8 8 8 8 8 8 8 8 8 8 8 WAIT:2000 SNAP:play_walk WAIT:20000 SNAP:play_abbot \
	    BSP WAIT:500 SNAP:play_pause ENTER WAIT:300 EXIT WAIT:300 EXIT && \
	  for n in disk frase2 play_title play_manuscript play_start play_walk play_abbot play_pause; do \
	    $(PYTHON) ../../../test/sim/render.py $$n $$n.png; done; fi

clean:
	-rm -fR $(BUILD_DIR)

-include $(wildcard $(OBJ_DIR)/*.d)

.PHONY: all zip test sim shots clean
