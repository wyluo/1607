cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += chips/
obj-y += rptun.o
obj-y += rptun_dump.o
obj-y += rptun_ping.o
obj-y += rptun_osif.o


subdir-ccflags-y += -Iplatform/hal \
		    -Iservices/openamp/open-amp/lib

