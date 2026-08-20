#
# Makefile for build ANT system API demo test code
#
# this file is encoded UTF-8 no bom
#

#chip option
p = best1700

CUR = .

PARENT_DIR =  ../

OBJ_DIR = $(CUR)/out/$(p)
SRC_DIR = $(CUR)/src/$(p)
SRC_DIR_COM = $(CUR)/src
CHIP_DIR = $(CUR)/chip
TOOL_DIR = $(CUR)/tool
AOS_DIR = ../../platform/drivers/bt/$(p)

DEBUG = y
ifeq ($(DEBUG),)
DEBUG = n
endif

##############################################
## compiler tools and other tools declare:

COMPILER_PREFIX = arm-none-eabi-

CC      := $(COMPILER_PREFIX)gcc
CXX     := $(COMPILER_PREFIX)g++
AR      := $(COMPILER_PREFIX)ar
STRIP   := $(COMPILER_PREFIX)strip
NM		:= $(COMPILER_PREFIX)nm
OBJCOPY	:= $(COMPILER_PREFIX)objcopy
OBJDUMP := $(COMPILER_PREFIX)objdump

CP		:= cp
MV		:= mv
LN		:= ln
RM		:= del /s /q

##############################################
## compile options
#header file path

#Compile flags
CFLAGS      += -mcpu=cortex-m33+nodsp -mthumb -mabi=aapcs -mfloat-abi=soft -mfpu=vfp -fms-extensions -fno-aggressive-loop-optimizations -ffunction-sections -fdata-sections -MD -Wall -Werror -Wchar-subscripts -Wformat -Wuninitialized -Winit-self -Wignored-qualifiers -Wswitch-default -Wunused -Wundef -std=c99  $(addprefix -I$(PARENT_DIR), $(INCLUDEDIRS))
CXXFLAGS    +=

LDFLAGS     += -mthumb -mcpu=cortex-m33+nodsp -nostartfiles -Wl,--cref -O1 -flto -ffunction-sections -fdata-sections --specs=nosys.specs --specs=nano.specs -Wl,-Map=$(OBJ_DIR)/patch_map.txt -Tpatch_lds.txt -L$(CHIP_DIR)/$(p) -Wl,--print-memory-usage

CFLAGS      += -I$(CHIP_DIR)/$(p)

ifeq ($(DEBUG), y)
CFLAGS += -g3 -O1
else
CFLAGS += -O2
endif

ifeq ($(p), best1700)
CFLAGS += -DBTC_RAM_BASE_ADDR=0x68000000
CFLAGS += -DREG_ANTIPCORE_BASE_ADDR=0x6d060000
else
CFLAGS += -DBTC_RAM_BASE_ADDR=0xC0000000
CFLAGS += -DREG_ANTIPCORE_BASE_ADDR=0xD0240000
endif
ANT_STACK_SUPPORT=1
ifeq ($(ANT_STACK_SUPPORT),1)
CFLAGS += -DANT_STACK_SUPPORT
endif

# Check if OBJ_DIR exists
ifeq ($(wildcard $(OBJ_DIR)),)
# If it doesn't exist, create the directory and clean the files
$(shell mkdir -p $(OBJ_DIR))
else
# If it exists, clean the files in OBJ_DIR
$(shell rm -f $(OBJ_DIR)/*)
endif
##############################################
## files to be related

APPNAME = $(OBJ_DIR)/patch_elf.elf
PATCHMAP = $(OBJ_DIR)/patch_map.txt
HEADERFILE = $(OBJ_DIR)/*.h


SRCS = $(wildcard $(SRC_DIR)/*.c $(SRC_DIR)/*.s $(SRC_DIR_COM)/*.s $(SRC_DIR_COM)/*.c)

OBJS = $(patsubst %.s,%.o,$(patsubst %.c,%.o,$(SRCS)))

ALL_OBJS = $(subst $(SRC_DIR_COM),$(OBJ_DIR),$(subst $(SRC_DIR),$(OBJ_DIR),$(OBJS)))

DEPS := $(patsubst %.o,%.d,$(ALL_OBJS))

##############################################
##############################################
## Build application if specified, link this object with local libs
.PHONY : all clean

all: $(APPNAME)

#check patch option
ifeq ($(findstring $(p),"best1700", "best2007"),)
	@echo patch build fail,error option = $(p)
endif

-include $(DEPS)

$(APPNAME): $(ALL_OBJS)
	@echo "Creating application $@ ..."
	$(CC) $(ALL_OBJS) $(LIBS) $(LOCAL_LIBS) $(LDFLAGS) -o $@
	@echo "Creating application $@ finished."
	$(OBJCOPY) -O binary $(APPNAME) $(OBJ_DIR)/patch.bin
	$(OBJDUMP) -ldS $@ > $(OBJ_DIR)/patch.asm
	$(NM) -n $@ > $(OBJ_DIR)/patch_symbol_raw.txt
	@echo "patch build option = $(p)"
	python $(CHIP_DIR)/bin_hex_file.py $(p)
	cp $(OBJ_DIR)/ant_stack_$(p).h $(AOS_DIR)

## Compilation target for C files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(UPDATE_VERSION_CMD)
	@echo "Compiling C file:$< ..."
	$(CC) -c $(CFLAGS) -o $@ $<

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.s
	@echo "Compiling C file:$< ..."
	$(CC) -c $(CFLAGS) -o $@ $<

$(OBJ_DIR)/%.o: $(SRC_DIR_COM)/%.c
	@echo "Compiling C file:$< ..."
	$(CC) -c $(CFLAGS) -o $@ $<

$(OBJ_DIR)/%.o: $(SRC_DIR_COM)/%.s
	@echo "Compiling C file:$< ..."
	$(CC) -c $(CFLAGS) -o $@ $<
## Compilation target for C++ files
#%.o:%.cpp
#	@echo "C++ compiling $< ..."
#	$(CXX) -c $(CDEP_FLAG) $(CFLAGS) $(CPPFLAGS) -o $@ $<

##############################################
##############################################

.PHONY : clean
clean:
	@echo "Cleaning files ..."
	rm -f out/$(p)/*.o out/$(p)/*.bin out/$(p)/*.h out/$(p)/*.asm out/$(p)/*.d out/$(p)/*.elf
	@echo "Cleaning files finished."

##############################################
