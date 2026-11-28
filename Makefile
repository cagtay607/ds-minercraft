TARGET   := MinerCraftDS
DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
LIBNDS   := $(DEVKITPRO)/libnds
CALICO   := $(DEVKITPRO)/calico
CC       := $(DEVKITARM)/bin/arm-none-eabi-gcc

ARCH    := -march=armv5te -mtune=arm946e-s
CFLAGS  := -g -Wall -O2 -ffunction-sections -fdata-sections -fomit-frame-pointer -ffast-math $(ARCH) -I$(LIBNDS)/include -I$(CALICO)/include -D__NDS__ -DARM9
LDFLAGS := -specs=$(CALICO)/share/ds9.specs -g $(ARCH) -Wl,--gc-sections -L$(LIBNDS)/lib -L$(CALICO)/lib
LIBS    := -lfat -lnds9 -lcalico_ds9

ARM7 := $(firstword $(shell find $(DEVKITPRO) -name 'ds7*.elf' 2>/dev/null | sort) $(wildcard $(LIBNDS)/default.elf))

all: $(TARGET).nds

$(TARGET).elf: main.c ds_input.h
	$(CC) $(CFLAGS) main.c -o $@ $(LDFLAGS) $(LIBS)

$(TARGET).nds: $(TARGET).elf
	@echo "ARM7: $(ARM7)"
	@test -n "$(ARM7)" || (echo "ARM7 dosyasi bulunamadi. Mevcut elf dosyalari:"; find $(DEVKITPRO) -name "*.elf" 2>/dev/null; exit 1)
	ndstool -c $@ -9 $< -7 $(ARM7)

clean:
	rm -f *.elf *.nds *.map
