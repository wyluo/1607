
KBUILD_CPPFLAGS += -DOS_WRAP_MALLOC  #disable net_memory api

LDFLAGS_IMAGE += --wrap _malloc_r --wrap _calloc_r --wrap _free_r --wrap _realloc_r
LDFLAGS_IMAGE += --wrap _malloc_usable_size_r --wrap _memalign_r

LDFLAGS_IMAGE += -wrap printf
KBUILD_CPPFLAGS += -fno-builtin-printf

KBUILD_CPPFLAGS += -isystem $(srctree)/libc_adapter/newlibc/machine/include/

export LIBC_ADAPT_NET_EN ?= 0
ifeq ($(LIBC_ADAPT_NET_EN),1)
KBUILD_CPPFLAGS += -isystem $(srctree)/libc_adapter/newlibc/net/include/
endif

OS_KERNEL := $(shell echo $(KERNEL) | tr '[A-Z]' '[a-z]')
KBUILD_CPPFLAGS += -isystem $(srctree)/libc_adapter/newlibc/os/$(OS_KERNEL)/include/

export OS_HAVE_POSIX ?= 0
export NO_RETARGET_GCC ?= 1
NOSYS := 0

export LLD_PRINT_ENABLE ?= 0
ifeq ($(LLD_PRINT_ENABLE),1)
-include $(srctree)/libc_adapter/newlibc/os/$(OS_KERNEL)/$(OS_KERNEL).mk
# LDFLAGS_IMAGE += -wrap sprintf # disable
LDFLAGS_IMAGE += -wrap vsprintf
LDFLAGS_IMAGE += -wrap vsnprintf
LDFLAGS_IMAGE += -wrap snprintf
# prevent stack overflow cfg
KBUILD_CPPFLAGS += -DAPP_PROMPT_HDR_STACK_SZ=1024*3
KBUILD_CPPFLAGS += -DLLD_PRINT_ENABLE
endif
