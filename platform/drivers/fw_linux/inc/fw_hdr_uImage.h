/***************************************************************************
 *
 * Copyright 2015-2023 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __FW_HDR_UIMAGE_H__
#define __FW_HDR_UIMAGE_H__

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Operating System Codes
 *
 */
enum {
    IH_OS_INVALID		= 0,	/* Invalid OS	*/
    IH_OS_OPENBSD,			/* OpenBSD	*/
    IH_OS_NETBSD,			/* NetBSD	*/
    IH_OS_FREEBSD,			/* FreeBSD	*/
    IH_OS_4_4BSD,			/* 4.4BSD	*/
    IH_OS_LINUX,			/* Linux	*/
    IH_OS_SVR4,			/* SVR4		*/
    IH_OS_ESIX,			/* Esix		*/
    IH_OS_SOLARIS,			/* Solaris	*/
    IH_OS_IRIX,			/* Irix		*/
    IH_OS_SCO,			/* SCO		*/
    IH_OS_DELL,			/* Dell		*/
    IH_OS_NCR,			/* NCR		*/
    IH_OS_LYNXOS,			/* LynxOS	*/
    IH_OS_VXWORKS,			/* VxWorks	*/
    IH_OS_PSOS,			/* pSOS		*/
    IH_OS_QNX,			/* QNX		*/
    IH_OS_U_BOOT,			/* Firmware	*/
    IH_OS_RTEMS,			/* RTEMS	*/
    IH_OS_ARTOS,			/* ARTOS	*/
    IH_OS_UNITY,			/* Unity OS	*/
    IH_OS_INTEGRITY,		/* INTEGRITY	*/
    IH_OS_OSE,			/* OSE		*/
    IH_OS_PLAN9,			/* Plan 9	*/
    IH_OS_OPENRTOS,		/* OpenRTOS	*/
    IH_OS_ARM_TRUSTED_FIRMWARE,     /* ARM Trusted Firmware */
    IH_OS_TEE,			/* Trusted Execution Environment */
    IH_OS_OPENSBI,			/* RISC-V OpenSBI */
    IH_OS_EFI,			/* EFI Firmware (e.g. GRUB2) */

    IH_OS_COUNT,
};

/*
 * CPU Architecture Codes (supported by Linux)
 *
 */
enum {
    IH_ARCH_INVALID		= 0,	/* Invalid CPU	*/
    IH_ARCH_ALPHA,			/* Alpha	*/
    IH_ARCH_ARM,			/* ARM		*/
    IH_ARCH_I386,			/* Intel x86	*/
    IH_ARCH_IA64,			/* IA64		*/
    IH_ARCH_MIPS,			/* MIPS		*/
    IH_ARCH_MIPS64,			/* MIPS	 64 Bit */
    IH_ARCH_PPC,			/* PowerPC	*/
    IH_ARCH_S390,			/* IBM S390	*/
    IH_ARCH_SH,			/* SuperH	*/
    IH_ARCH_SPARC,			/* Sparc	*/
    IH_ARCH_SPARC64,		/* Sparc 64 Bit */
    IH_ARCH_M68K,			/* M68K		*/
    IH_ARCH_NIOS,			/* Nios-32	*/
    IH_ARCH_MICROBLAZE,		/* MicroBlaze   */
    IH_ARCH_NIOS2,			/* Nios-II	*/
    IH_ARCH_BLACKFIN,		/* Blackfin	*/
    IH_ARCH_AVR32,			/* AVR32	*/
    IH_ARCH_ST200,			/* STMicroelectronics ST200  */
    IH_ARCH_SANDBOX,		/* Sandbox architecture (test only) */
    IH_ARCH_NDS32,			/* ANDES Technology - NDS32  */
    IH_ARCH_OPENRISC,		/* OpenRISC 1000  */
    IH_ARCH_ARM64,			/* ARM64	*/
    IH_ARCH_ARC,			/* Synopsys DesignWare ARC */
    IH_ARCH_X86_64,			/* AMD x86_64, Intel and Via */
    IH_ARCH_XTENSA,			/* Xtensa	*/
    IH_ARCH_RISCV,			/* RISC-V */

    IH_ARCH_COUNT,
};

/*
 * Image Types
 *
 */
enum image_type_t {
    IH_TYPE_INVALID		= 0,	/* Invalid Image		*/
    IH_TYPE_STANDALONE,		/* Standalone Program		*/
    IH_TYPE_KERNEL,			/* OS Kernel Image		*/
    IH_TYPE_RAMDISK,		/* RAMDisk Image		*/
    IH_TYPE_MULTI,			/* Multi-File Image		*/
    IH_TYPE_FIRMWARE,		/* Firmware Image		*/
    IH_TYPE_SCRIPT,			/* Script file			*/
    IH_TYPE_FILESYSTEM,		/* Filesystem Image (any type)	*/
    IH_TYPE_FLATDT,			/* Binary Flat Device Tree Blob	*/
    IH_TYPE_KWBIMAGE,		/* Kirkwood Boot Image		*/
    IH_TYPE_IMXIMAGE,		/* Freescale IMXBoot Image	*/
    IH_TYPE_UBLIMAGE,		/* Davinci UBL Image		*/
    IH_TYPE_OMAPIMAGE,		/* TI OMAP Config Header Image	*/
    IH_TYPE_AISIMAGE,		/* TI Davinci AIS Image		*/
    /* OS Kernel Image, can run from any load address */
    IH_TYPE_KERNEL_NOLOAD,
    IH_TYPE_PBLIMAGE,		/* Freescale PBL Boot Image	*/
    IH_TYPE_MXSIMAGE,		/* Freescale MXSBoot Image	*/
    IH_TYPE_GPIMAGE,		/* TI Keystone GPHeader Image	*/
    IH_TYPE_ATMELIMAGE,		/* ATMEL ROM bootable Image	*/
    IH_TYPE_SOCFPGAIMAGE,		/* Altera SOCFPGA CV/AV Preloader */
    IH_TYPE_X86_SETUP,		/* x86 setup.bin Image		*/
    IH_TYPE_LPC32XXIMAGE,		/* x86 setup.bin Image		*/
    IH_TYPE_LOADABLE,		/* A list of typeless images	*/
    IH_TYPE_RKIMAGE,		/* Rockchip Boot Image		*/
    IH_TYPE_RKSD,			/* Rockchip SD card		*/
    IH_TYPE_RKSPI,			/* Rockchip SPI image		*/
    IH_TYPE_ZYNQIMAGE,		/* Xilinx Zynq Boot Image */
    IH_TYPE_ZYNQMPIMAGE,		/* Xilinx ZynqMP Boot Image */
    IH_TYPE_ZYNQMPBIF,		/* Xilinx ZynqMP Boot Image (bif) */
    IH_TYPE_FPGA,			/* FPGA Image */
    IH_TYPE_VYBRIDIMAGE,	/* VYBRID .vyb Image */
    IH_TYPE_TEE,            /* Trusted Execution Environment OS Image */
    IH_TYPE_FIRMWARE_IVT,		/* Firmware Image with HABv4 IVT */
    IH_TYPE_PMMC,            /* TI Power Management Micro-Controller Firmware */
    IH_TYPE_STM32IMAGE,		/* STMicroelectronics STM32 Image */
    IH_TYPE_SOCFPGAIMAGE_V1,	/* Altera SOCFPGA A10 Preloader	*/
    IH_TYPE_MTKIMAGE,		/* MediaTek BootROM loadable Image */
    IH_TYPE_IMX8MIMAGE,		/* Freescale IMX8MBoot Image	*/
    IH_TYPE_IMX8IMAGE,		/* Freescale IMX8Boot Image	*/
    IH_TYPE_COPRO,			/* Coprocessor Image for remoteproc*/
    IH_TYPE_SUNXI_EGON,		/* Allwinner eGON Boot Image */
    IH_TYPE_SUNXI_TOC0,		/* Allwinner TOC0 Boot Image */
    IH_TYPE_FDT_LEGACY,		/* Binary Flat Device Tree Blob	in a Legacy Image */

    IH_TYPE_COUNT,			/* Number of image types */
};

/*
 * Compression Types
 *
 */
enum {
    IH_COMP_NONE		= 0,	/*  No	 Compression Used	*/
    IH_COMP_GZIP,			/* gzip	 Compression Used	*/
    IH_COMP_BZIP2,			/* bzip2 Compression Used	*/
    IH_COMP_LZMA,			/* lzma  Compression Used	*/
    IH_COMP_LZO,			/* lzo   Compression Used	*/
    IH_COMP_LZ4,			/* lz4   Compression Used	*/
    IH_COMP_ZSTD,			/* zstd   Compression Used	*/

    IH_COMP_COUNT,
};

#define LZ4F_MAGIC 0x184D2204 /* LZ4 Magic Number		*/
#define IH_MAGIC 0x27051956   /* Image Magic Number		*/
#define IH_NMLEN 32

struct legacy_img_hdr {
    uint32_t ih_magic;         /* Image Header Magic Number	*/
    uint32_t ih_hcrc;          /* Image Header CRC Checksum	*/
    uint32_t ih_time;          /* Image Creation Timestamp	*/
    uint32_t ih_size;          /* Image Data Size		*/
    uint32_t ih_load;          /* Data	 Load  Address		*/
    uint32_t ih_ep;            /* Entry Point Address		*/
    uint32_t ih_dcrc;          /* Image Data CRC Checksum	*/
    uint8_t ih_os;             /* Operating System		*/
    uint8_t ih_arch;           /* CPU architecture		*/
    uint8_t ih_type;           /* Image Type			*/
    uint8_t ih_comp;           /* Compression Type		*/
    uint8_t ih_name[IH_NMLEN]; /* Image Name		*/
};

#define NTOHL(x) ((0xff000000 & x << 24) | (0x00ff0000 & x << 8) | (0x0000ff00 & x >> 8) | (0x000000ff & x >> 24))
#define NTOHS(x) ((0xff00 & x << 8) | (0x00ff & x >> 8))

#define LINUX_IMG_FLASH_OFFS 	(0x20000)
#define LINUX_IMG_FLASH_BASE 	(FLASH_BASE)//(FLASH_NC_BASE)

#define CASE_ENUM(e) case e: return "["#e"]"

static inline char *os_type_to_str(uint32_t type)
{
    switch (type) {
    CASE_ENUM(IH_OS_INVALID);
    CASE_ENUM(IH_OS_OPENBSD);
    CASE_ENUM(IH_OS_NETBSD);
    CASE_ENUM(IH_OS_FREEBSD);
    CASE_ENUM(IH_OS_4_4BSD);
    CASE_ENUM(IH_OS_LINUX);
    CASE_ENUM(IH_OS_SVR4);
    CASE_ENUM(IH_OS_ESIX);
    CASE_ENUM(IH_OS_SOLARIS);
    CASE_ENUM(IH_OS_IRIX);
    CASE_ENUM(IH_OS_SCO);
    CASE_ENUM(IH_OS_DELL);
    CASE_ENUM(IH_OS_NCR);
    CASE_ENUM(IH_OS_LYNXOS);
    CASE_ENUM(IH_OS_VXWORKS);
    CASE_ENUM(IH_OS_PSOS);
    CASE_ENUM(IH_OS_QNX);
    CASE_ENUM(IH_OS_U_BOOT);
    CASE_ENUM(IH_OS_RTEMS);
    CASE_ENUM(IH_OS_ARTOS);
    CASE_ENUM(IH_OS_UNITY);
    CASE_ENUM(IH_OS_INTEGRITY);
    CASE_ENUM(IH_OS_OSE);
    CASE_ENUM(IH_OS_PLAN9);
    CASE_ENUM(IH_OS_OPENRTOS);
    CASE_ENUM(IH_OS_ARM_TRUSTED_FIRMWARE);
    CASE_ENUM(IH_OS_TEE);
    CASE_ENUM(IH_OS_OPENSBI);
    CASE_ENUM(IH_OS_EFI);
    CASE_ENUM(IH_OS_COUNT);
    }
    return "[ ]";
}

static inline char *cpu_arch_to_str(uint32_t type)
{
    switch (type) {
    CASE_ENUM(IH_ARCH_INVALID);
    CASE_ENUM(IH_ARCH_ALPHA);
    CASE_ENUM(IH_ARCH_ARM);
    CASE_ENUM(IH_ARCH_I386);
    CASE_ENUM(IH_ARCH_IA64);
    CASE_ENUM(IH_ARCH_MIPS);
    CASE_ENUM(IH_ARCH_MIPS64);
    CASE_ENUM(IH_ARCH_PPC);
    CASE_ENUM(IH_ARCH_S390);
    CASE_ENUM(IH_ARCH_SH);
    CASE_ENUM(IH_ARCH_SPARC);
    CASE_ENUM(IH_ARCH_SPARC64);
    CASE_ENUM(IH_ARCH_M68K);
    CASE_ENUM(IH_ARCH_NIOS);
    CASE_ENUM(IH_ARCH_MICROBLAZE);
    CASE_ENUM(IH_ARCH_NIOS2);
    CASE_ENUM(IH_ARCH_BLACKFIN);
    CASE_ENUM(IH_ARCH_AVR32);
    CASE_ENUM(IH_ARCH_ST200);
    CASE_ENUM(IH_ARCH_SANDBOX);
    CASE_ENUM(IH_ARCH_NDS32);
    CASE_ENUM(IH_ARCH_OPENRISC);
    CASE_ENUM(IH_ARCH_ARM64);
    CASE_ENUM(IH_ARCH_ARC);
    CASE_ENUM(IH_ARCH_X86_64);
    CASE_ENUM(IH_ARCH_XTENSA);
    CASE_ENUM(IH_ARCH_RISCV);
    CASE_ENUM(IH_ARCH_COUNT);
    }
    return "[ ]";
}

static inline char *image_type_to_str(uint32_t type)
{
    switch (type) {
    CASE_ENUM(IH_TYPE_INVALID);
    CASE_ENUM(IH_TYPE_STANDALONE);
    CASE_ENUM(IH_TYPE_KERNEL);
    CASE_ENUM(IH_TYPE_RAMDISK);
    CASE_ENUM(IH_TYPE_MULTI);
    CASE_ENUM(IH_TYPE_FIRMWARE);
    CASE_ENUM(IH_TYPE_SCRIPT);
    CASE_ENUM(IH_TYPE_FILESYSTEM);
    CASE_ENUM(IH_TYPE_FLATDT);
    CASE_ENUM(IH_TYPE_KWBIMAGE);
    CASE_ENUM(IH_TYPE_IMXIMAGE);
    CASE_ENUM(IH_TYPE_UBLIMAGE);
    CASE_ENUM(IH_TYPE_OMAPIMAGE);
    CASE_ENUM(IH_TYPE_AISIMAGE);
    CASE_ENUM(IH_TYPE_KERNEL_NOLOAD);
    CASE_ENUM(IH_TYPE_PBLIMAGE);
    CASE_ENUM(IH_TYPE_MXSIMAGE);
    CASE_ENUM(IH_TYPE_GPIMAGE);
    CASE_ENUM(IH_TYPE_ATMELIMAGE);
    CASE_ENUM(IH_TYPE_SOCFPGAIMAGE);
    CASE_ENUM(IH_TYPE_X86_SETUP);
    CASE_ENUM(IH_TYPE_LPC32XXIMAGE);
    CASE_ENUM(IH_TYPE_LOADABLE);
    CASE_ENUM(IH_TYPE_RKIMAGE);
    CASE_ENUM(IH_TYPE_RKSD);
    CASE_ENUM(IH_TYPE_RKSPI);
    CASE_ENUM(IH_TYPE_ZYNQIMAGE);
    CASE_ENUM(IH_TYPE_ZYNQMPIMAGE);
    CASE_ENUM(IH_TYPE_ZYNQMPBIF);
    CASE_ENUM(IH_TYPE_FPGA);
    CASE_ENUM(IH_TYPE_VYBRIDIMAGE);
    CASE_ENUM(IH_TYPE_TEE);
    CASE_ENUM(IH_TYPE_FIRMWARE_IVT);
    CASE_ENUM(IH_TYPE_PMMC);
    CASE_ENUM(IH_TYPE_STM32IMAGE);
    CASE_ENUM(IH_TYPE_SOCFPGAIMAGE_V1);
    CASE_ENUM(IH_TYPE_MTKIMAGE);
    CASE_ENUM(IH_TYPE_IMX8MIMAGE);
    CASE_ENUM(IH_TYPE_IMX8IMAGE);
    CASE_ENUM(IH_TYPE_COPRO);
    CASE_ENUM(IH_TYPE_SUNXI_EGON);
    CASE_ENUM(IH_TYPE_SUNXI_TOC0);
    CASE_ENUM(IH_TYPE_FDT_LEGACY);
    CASE_ENUM(IH_TYPE_COUNT);
    }
    return "[ ]";
}

static inline char *comp_type_to_str(uint32_t type)
{
    switch (type) {
    CASE_ENUM(IH_COMP_NONE);
    CASE_ENUM(IH_COMP_GZIP);
    CASE_ENUM(IH_COMP_BZIP2);
    CASE_ENUM(IH_COMP_LZMA);
    CASE_ENUM(IH_COMP_LZO);
    CASE_ENUM(IH_COMP_LZ4);
    CASE_ENUM(IH_COMP_ZSTD);
    CASE_ENUM(IH_COMP_COUNT);
    }
    return "[ ]";
}

#ifdef __cplusplus
}
#endif

#endif
