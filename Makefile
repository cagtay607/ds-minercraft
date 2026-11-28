
Makefile
ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM tanimli degil")
endif
ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO tanimli degil")
endif
 
TARGET := MinerCraftDS
LIBNDS := $(DEVKITPRO)/libnds
CALICO := $(DEVKITPRO)/calico
CC     := $(DEVKITARM)/bin/arm-none-eabi-gcc
 
ARCH    := -march=armv5te -mtune=arm946e-s
CFLAGS  := -g -Wall -O2 -ffunction-sections -fdata-sections -fomit-frame-pointer -ffast-math $(ARCH) \
           -I$(LIBNDS)/include -I$(CALICO)/include -D__NDS__ -DARM9
LDFLAGS := -specs=$(CALICO)/share/ds9.specs -g $(ARCH) -Wl,--gc-sections \
           -L$(LIBNDS)/lib -L$(CALICO)/lib
LIBS    := -lfat -lnds9 -lcalico_ds9
 
# ARM7 cekirdegi: calico'nun ds7 dosyasi (varsa), yoksa eski libnds default.elf
ARM7 := $(firstword $(wildcard $(CALICO)/bin/ds7_maxmod.elf $(CALICO)/bin/ds7.elf $(LIBNDS)/default.elf))
 
all: $(TARGET).nds
 
$(TARGET).elf: main.c ds_input.h
	$(CC) $(CFLAGS) main.c -o $@ $(LDFLAGS) $(LIBS)
 
$(TARGET).nds: $(TARGET).elf
	@echo "ARM7: $(ARM7)"
	ndstool -c $@ -9 $< -7 $(ARM7)
 
clean:
	rm -f *.elf *.nds *.map
