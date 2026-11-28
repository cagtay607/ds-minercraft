
Makefile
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
 
TEMPLATE := $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
 
include $(TEMPLATE)
