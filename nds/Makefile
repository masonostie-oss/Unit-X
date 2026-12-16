# DS build: needs devkitPro (devkitARM + libnds). Output ironfall.nds. For DSi-enhanced add -DDSI_MODE later.
ifeq ($(strip $(DEVKITARM)),)
$(error Set DEVKITARM (install devkitPro))
endif
include $(DEVKITARM)/ds_rules
TARGET := ironfall
SRC := nds_main.c ../core/ow_game.c ../core/ow_sintab.c
CFLAGS := -std=gnu99 -O2 -march=armv5te -mtune=arm946e-s -I$(LIBNDS)/include -DARM9
LDFLAGS := -specs=ds_arm9.specs -L$(LIBNDS)/lib -lnds9
$(TARGET).nds: $(TARGET).elf
	ndstool -c $@ -9 $<
$(TARGET).elf: $(SRC)
	$(CC) $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
