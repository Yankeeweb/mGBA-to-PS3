.SUFFIXES:
THIS_MAKEFILE := $(abspath $(firstword $(MAKEFILE_LIST)))
HERE := $(patsubst %/,%,$(dir $(THIS_MAKEFILE)))
ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment.")
endif
include $(PSL1GHT)/ppu_rules
PROGRAM := rsxkit_test05_xrgb8888_no_core
TITLE := RSXKit Test 05 XRGB8888 no core
APPID := RSXK00003
CONTENTID := UP0001-$(APPID)_00-0000000000000000
LIB := $(abspath $(HERE)/../../rsxkit)
OUT := $(HERE)/build
OBJ := $(OUT)/obj
MACHDEP := -mcpu=cell -mhard-float -fmodulo-sched -ffunction-sections -fdata-sections
CFLAGS := -std=gnu11 -O2 -Wall -Wextra $(MACHDEP) -I$(PSL1GHT)/ppu/include -I$(LIB)/include
.PHONY: all pkg clean
all: $(OUT)/$(PROGRAM).elf $(OUT)/$(PROGRAM).self
pkg: $(OUT)/$(PROGRAM).pkg
$(OUT)/rsxkit/librsxkit.a:
	$(MAKE) --no-print-directory -C $(LIB) OUT=$(OUT)/rsxkit
	@test -s $@
$(OBJ)/main.o: $(HERE)/main.c
	@mkdir -p $(@D)
	ppu-gcc $(CFLAGS) -c $< -o $@
$(OBJ)/rsxkit_smoke_stubs.o: $(HERE)/rsxkit_smoke_stubs.c
	@mkdir -p $(@D)
	ppu-gcc $(CFLAGS) -I$(LIB)/src -c $< -o $@
$(OUT)/$(PROGRAM).raw.elf: $(OBJ)/main.o $(OBJ)/rsxkit_smoke_stubs.o $(OUT)/rsxkit/librsxkit.a
	ppu-gcc $(MACHDEP) -L$(PSL1GHT)/ppu/lib $(OBJ)/main.o $(OBJ)/rsxkit_smoke_stubs.o $(OUT)/rsxkit/librsxkit.a -lrsx -lgcm_sys -lio -lsysutil -lsysfs -lsysmodule -lrt -llv2 -lm -o $@
$(OUT)/$(PROGRAM).elf: $(OUT)/$(PROGRAM).raw.elf
	ppu-strip $< -o $@
	sprxlinker $@
$(OUT)/$(PROGRAM).self: $(OUT)/$(PROGRAM).elf
	make_self $< $@ >/dev/null
$(OUT)/$(PROGRAM).pkg: $(OUT)/$(PROGRAM).elf $(PS3DEV)/bin/ICON0.PNG
	rm -rf $(OBJ)/pkg && mkdir -p $(OBJ)/pkg/USRDIR
	cp $(PS3DEV)/bin/ICON0.PNG $(OBJ)/pkg/ICON0.PNG
	make_self_npdrm $< $(OBJ)/pkg/USRDIR/EBOOT.BIN $(CONTENTID) >/dev/null
	sfo --title "$(TITLE)" --appid "$(APPID)" -f $(PS3DEV)/bin/sfo.xml $(OBJ)/pkg/PARAM.SFO
	pkg --contentid $(CONTENTID) $(OBJ)/pkg/ $@
	cp $@ $(basename $@).gnpdrm.pkg
	package_finalize $(basename $@).gnpdrm.pkg
clean:
	rm -rf $(OUT)
