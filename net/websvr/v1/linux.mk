

CUR := $(shell pwd)
TOPDIR := $(CUR)
CC := gcc
CXX := g++
AR := ar

INCLUDES = -I./
DEFS :=
SRCS :=
OBJS :=
LIBS :=

DIR_UTILS 		:= $(TOPDIR)/dep/utils
DIR_OPEN_SOURCE := $(TOPDIR)/dep/opensrc
DIR_SRC 		:= $(TOPDIR)/src
DIR_SHTTPD 		:= $(TOPDIR)/src/shttpd
DIR_TEST  		:= $(CUR)/test



#########################  CFLAGS     ##############################
CFLAGS += -g -Wall

#########################  DEFS         ##############################
DEFS += -DNO_SSL

#########################  SRCS     ##############################
#utils
INCLUDES += -I$(DIR_UTILS)
INCLUDES += -I$(DIR_UTILS)/net
INCLUDES += -I$(DIR_UTILS)/func_map
INCLUDES += -I$(DIR_UTILS)/thread
INCLUDES += -I$(DIR_UTILS)/list
INCLUDES += -I$(DIR_UTILS)/pipe
INCLUDES += -I$(DIR_UTILS)/time
INCLUDES += -I$(DIR_UTILS)/cJSON
INCLUDES += -I$(DIR_UTILS)/sink
INCLUDES += -I$(DIR_UTILS)/http
LIBS += $(DIR_UTILS)/libutils.a


INCLUDES += -I$(DIR_SHTTPD)
SRCS += $(DIR_SHTTPD)/string.c
SRCS += $(DIR_SHTTPD)/shttpd.c
SRCS += $(DIR_SHTTPD)/log.c
SRCS += $(DIR_SHTTPD)/auth.c
SRCS += $(DIR_SHTTPD)/md5.c
SRCS += $(DIR_SHTTPD)/cgi.c
SRCS += $(DIR_SHTTPD)/io_ssi.c
SRCS += $(DIR_SHTTPD)/io_file.c
SRCS += $(DIR_SHTTPD)/io_socket.c
SRCS += $(DIR_SHTTPD)/io_ssl.c
SRCS += $(DIR_SHTTPD)/io_socket.c
SRCS += $(DIR_SHTTPD)/io_emb.c
SRCS += $(DIR_SHTTPD)/io_dir.c
SRCS += $(DIR_SHTTPD)/io_cgi.c
SRCS += $(DIR_SHTTPD)/compat_unix.c

SRCS += $(DIR_TEST)/test_main.c
SRCS += $(DIR_TEST)/test_org.c
SRCS += $(DIR_TEST)/test_filelist.c
# SRCS += $(DIR_TEST)/test_listplayer.c
# SRCS += $(DIR_TEST)/test_nplayer.c


SRCS += main.c

#########################  LIBS        ##############################
LIBS += -lpthread -lm -lz 
CFLAGS += -Wl,-rpath,$(TARGET_OPENSRC)/lib

TARGET := app

OBJS += $(patsubst %.c,%.o,$(SRCS))
COMPILE := $(CC) $(DEFS) $(INCLUDES) $(CFLAGS)
COMPILE_CXX := $(CXX) $(DEFS) $(INCLUDES) $(CFLAGS)
LINK = $(CC)


all: prepare $(TARGET)
	@echo Made all in `pwd`

prepare:
	make -C $(TOPDIR)/dep

app: $(OBJS) $(LIBS)
	@$(COMPILE) -o $@ $^

%.o:%.c
	@echo $@
	@$(COMPILE)  -c $< -o $@

clean:
	make clean -C $(TOPDIR)/dep
	@for i in $(OBJS); do if [ -f $$i ];then rm $$i; fi done
	@for i in $(CLEAN_FILES); do if [ -f $$i ];then rm $$i; fi done
	@if [ -f $(TARGET) ];then rm $(TARGET); fi

unix:
	find ./ -name "*.c" | xargs dos2unix
	find ./ -name "*.h" | xargs dos2unix

distclean: clean

install:

.PHONY: all clean install distclean app unix

