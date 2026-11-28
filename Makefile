BLOCKSDS    ?= /opt/blocksds/core
BLOCKSDSEXT ?= /opt/blocksds/external

NAME           := MinerCraftDS
GAME_TITLE     := MinerCraft DS
GAME_SUBTITLE1 := Voxel madencilik
GAME_SUBTITLE2 := DS / DSi

SOURCEDIRS  := source
INCLUDEDIRS := source
LIBS        := -lnds9
LIBDIRS     := $(BLOCKSDS)/libs/libnds

TEMPLATE := $(firstword $(wildcard $(BLOCKSDS)/sys/default_makefiles/rom_arm9only/Makefile $(BLOCKSDS)/sys/default_makefiles/rom_combined/Makefile))

include $(TEMPLATE)
