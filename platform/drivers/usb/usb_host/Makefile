src_c := src/usb_host_core.c

ifeq ($(USB_HOST_UVC),1)
src_c += src/usb_host_uvc.c
endif

ifeq ($(USB_HOST_UVC_V4L2),1)
src_c += src/usb_host_v4l2_uvc.c
endif

ifeq ($(USB_SG_DMA),1)
subdir-ccflags-y += -DUSB_SG_DMA
# SG DMA path has its own implementation (usb_host_core.c with USB_SG_DMA),
# so src/usb_host.cpp and src/usb_utils.c are skipped intentionally.
else
src_c += src/usb_host.cpp src/usb_utils.c
endif

ifeq ($(USB_ISO),1)
subdir-ccflags-y += -DUSB_ISO
endif

src_obj := $(src_c)

src_obj := $(src_obj:.c=.o)
src_obj := $(src_obj:.cpp=.o)

libusbhost-y := $(src_obj)

obj-y := libusbhost.a

ccflags-y := -Iplatform -Iplatform/drivers/usb/usb_host/inc -Iplatform/drivers/ana  -Iplatform/hal -Iutils/hwtimer_list

CFLAGS_usb_host_core.o += -Iutils/hwtimer_list/

ifeq ($(USB_WAKEUP_OPEN),1)
CFLAGS_USBHost.o += -DUSB_WAKEUP_OPEN
endif

ifeq ($(USB_WAKEUP_RESET),1)
CFLAGS_USBHost.o += -DUSB_WAKEUP_RESET
endif
