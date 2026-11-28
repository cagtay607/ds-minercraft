ifeq ($(strip $(DEVKITARM)),)
$(error "DEVKITARM tanimli degil")
endif
ifeq ($(strip $(DEVKITPRO)),)
$(error "DEVKITPRO tanimli degil")
endif

TARGET := MinerCraftDS
LIBNDS := $(DEVKITPRO)/libnds
CC     := $(DEVKITARM)/bin/arm-none-eabi-gcc
ARCH   := -mthumb -mthumb-interwork
CFLAGS := -g -Wall -O2 -march=armv5te -mtune=arm946e-s -fomit-frame-pointer -ffast-math $(ARCH) -I$(LIBNDS)/include -DARM9
LDFLAGS := -specs=ds_arm9.specs -g $(ARCH) -L$(LIBNDS)/lib -lfat -lnds9

all: $(TARGET).nds

$(TARGET).elf: main.c ds_input.h
	$(CC) $(CFLAGS) main.c -o $@ $(LDFLAGS)

$(TARGET).nds: $(TARGET).elf
	ndstool -c $@ -9 $< -7 $(LIBNDS)/default.elf

clean:
	rm -f *.elf *.nds
