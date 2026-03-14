#---------------------------------------------------------------------------------
# JXQY-all-in-one Nintendo Switch Makefile
#---------------------------------------------------------------------------------
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=/opt/devkitpro")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

ROOT_DIR    := ../../..
ABS_ROOT    ?= $(abspath $(ROOT_DIR))

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
#---------------------------------------------------------------------------------
TARGET      := jxqy
BUILD       := build
APP_TITLE   := JXQY
APP_AUTHOR  := Upwinded
APP_VERSION := 1.0.0

# Lua and minilzo C source directories
LUA_SOURCES := $(ABS_ROOT)/ThirdParty/lua
LZO_SOURCES := $(ABS_ROOT)/ThirdParty/minilzo

#---------------------------------------------------------------------------------
# Source directories
#---------------------------------------------------------------------------------
SRC_DIRS    := $(ABS_ROOT)/src \
               $(ABS_ROOT)/src/Component \
               $(ABS_ROOT)/src/Element \
               $(ABS_ROOT)/src/Engine \
               $(ABS_ROOT)/src/File \
               $(ABS_ROOT)/src/Game \
               $(ABS_ROOT)/src/Game/Config \
               $(ABS_ROOT)/src/Game/Data \
               $(ABS_ROOT)/src/Game/GameManager \
               $(ABS_ROOT)/src/Game/Menu \
               $(ABS_ROOT)/src/Game/Scene \
               $(ABS_ROOT)/src/Game/Script \
               $(ABS_ROOT)/src/Image \
               $(ABS_ROOT)/src/Types \
               $(ABS_ROOT)/src/Weather \
               $(ABS_ROOT)/src/libconvert

INC_DIRS    := $(SRC_DIRS) \
               $(ABS_ROOT)/ThirdParty/lua \
               $(ABS_ROOT)/ThirdParty/minilzo

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH        := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

COMMON_FLAGS := -g -Wall -O2 -ffunction-sections \
               -D__SWITCH__ -DSHF_USE_SDL_MIXER -D_DEFAULT_SOURCE \
               $(ARCH) $(INCLUDE)

CFLAGS      := $(COMMON_FLAGS) -std=gnu11

CXXFLAGS    := $(COMMON_FLAGS) -std=gnu++17 -DLLONG_MAX=__LONG_LONG_MAX__ -DLLONG_MIN=\(-LLONG_MAX-1\) -DULLONG_MAX=\(LLONG_MAX*2ULL+1\)

ASFLAGS     := -g $(ARCH)
LDFLAGS     = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

#---------------------------------------------------------------------------------
# Libraries
#---------------------------------------------------------------------------------
LIBS := -lSDL2_mixer -lSDL2_ttf -lSDL2_image \
        -lSDL2 \
        -lEGL -lGLESv2 -lglapi -ldrm_nouveau \
        -lmpg123 -lmodplug -lopusfile -lopus -lvorbisidec -logg -lFLAC \
        -lfreetype -lharfbuzz -lfreetype \
        -lpng -ljpeg -lwebp \
        -lbz2 -lz \
        -lnx -lm

LIBDIRS     := $(PORTLIBS) $(LIBNX)

#---------------------------------------------------------------------------------
# Build rules
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT   := $(CURDIR)/$(TARGET)

export VPATH    := $(foreach dir,$(SRC_DIRS),$(dir)) \
                   $(LUA_SOURCES) $(LZO_SOURCES)

export DEPSDIR  := $(CURDIR)/$(BUILD)

# Collect C++ source files
CPPFILES := $(foreach dir,$(SRC_DIRS),$(notdir $(wildcard $(dir)/*.cpp)))

# Collect C source files from Lua (exclude lua.c, ltests.c, onelua.c which have main())
LUA_CFILES  := $(filter-out lua.c ltests.c onelua.c,$(notdir $(wildcard $(LUA_SOURCES)/*.c)))
# Collect C source files from minilzo (exclude testmini.c)
LZO_CFILES  := $(filter-out testmini.c,$(notdir $(wildcard $(LZO_SOURCES)/*.c)))
CFILES      := $(LUA_CFILES) $(LZO_CFILES)

export LD       := $(CXX)

export OFILES_SRC   := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)
export OFILES       := $(OFILES_SRC)

export INCLUDE  := $(foreach dir,$(INC_DIRS),-I$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                   -I$(CURDIR)/$(BUILD)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export NROFLAGS += --nacp=$(CURDIR)/$(TARGET).nacp

.PHONY: all clean

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).nro $(TARGET).nacp $(TARGET).elf *.map *.lst

#---------------------------------------------------------------------------------
else
.PHONY: all

DEPENDS := $(OFILES:.o=.d)

all: $(OUTPUT).nro

$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
