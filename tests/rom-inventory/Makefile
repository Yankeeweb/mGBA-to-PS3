.SUFFIXES:
ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment.")
endif
include $(PSL1GHT)/ppu_rules
TARGET ?= mgba_ps3_rom_inventory_v1
BUILD := build
SOURCES := source
TITLE ?= mGBA PS3 ROM Inventory V1
APPID ?= MGBA00017
CONTENTID := UP0001-$(APPID)_00-0000000000000000
CFLAGS = -O2 -Wall -Wextra -Werror -mcpu=cell $(MACHDEP) $(INCLUDE) -U__STRICT_ANSI__ -DPATH_MAX=4096 $(EXTRA_CFLAGS)
CXXFLAGS = $(CFLAGS)
LDFLAGS = $(MACHDEP) -Wl,-Map,$(notdir $@).map -Wl,--gc-sections
LIBS := -lsysutil -lsysfs -lsysmodule -llv2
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
export INCLUDE := -I$(CURDIR)/../mgba-first-image/source $(LIBPSL1GHT_INC) -I$(CURDIR)/$(BUILD)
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
