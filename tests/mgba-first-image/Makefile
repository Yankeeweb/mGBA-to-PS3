.SUFFIXES:
ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment.")
endif
include $(PSL1GHT)/ppu_rules
TARGET := mgba_ps3_04_rsxkit_xrgb8888_isolation
BUILD := build
SOURCES := source
INCLUDES := ../../mgba/include ../../mgba-build/include ../../mgba/src ../../rsxkit/include ../../rsxkit/src
TITLE := mGBA PS3 Test 04 XRGB8888 isolation
APPID := MGBA00008
CONTENTID := UP0001-$(APPID)_00-0000000000000000
CFLAGS = -O2 -Wall -mcpu=cell $(MACHDEP) $(INCLUDE) -U__STRICT_ANSI__ -DPATH_MAX=4096 -DBUILD_STATIC -DENABLE_DIRECTORIES -DENABLE_VFS -DENABLE_VFS_FD -DHAVE_LOCALTIME_R -DHAVE_REALPATH -DHAVE_SETLOCALE -DHAVE_STRDUP -DHAVE_STRLCPY -DHAVE_STRNDUP -DHAVE_VASPRINTF -DM_CORE_GBA -DCOLOR_16_BIT -DCOLOR_5_6_5
CXXFLAGS = $(CFLAGS)
LDFLAGS = $(MACHDEP) -Wl,-Map,$(notdir $@).map -Wl,--gc-sections
LIBS := ../../../mgba-build/libmgba.a ../../../rsxkit-build/librsxkit.a -lrsx -lgcm_sys -lio -lsysutil -lrt -lsysfs -lsysmodule -llv2 -lm
LIBDIRS :=
ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)
export BUILDDIR := $(CURDIR)/$(BUILD)
CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
sFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
SFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.S)))
BINFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.bin)))
ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif
export OFILES := $(addsuffix .o,$(BINFILES)) $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(sFILES:.s=.o) $(SFILES:.S=.o)
export INCLUDE := $(foreach dir,$(INCLUDES), -I$(CURDIR)/$(dir)) $(LIBPSL1GHT_INC) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(LIBPSL1GHT_LIB)
.PHONY: all pkg clean
all: $(BUILD)
pkg: $(TARGET).pkg
$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile $(OUTPUT).elf
clean:
	@rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).self $(OUTPUT).fake.self $(OUTPUT).pkg $(OUTPUT).gnpdrm.pkg
else
DEPENDS := $(OFILES:.o=.d)
$(OUTPUT).elf: $(OFILES)
%.bin.o: %.bin
	@$(bin2o)
-include $(DEPENDS)
endif
