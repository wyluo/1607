/****************************************************************************
 * arch/arm/src/bes/bes_memorymap.c
 *
 *   Copyright (C) 2016 Gregory Nutt. All rights reserved.
 *   Author: Gregory Nutt <gnutt@nuttx.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name NuttX nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <nuttx/config.h>

#include "mmu.h"

//#include "memorymap.h"
#include "plat_addr_map.h"

/****************************************************************************
 * Public Data
 ****************************************************************************/
#if defined(CONFIG_SMP)
#define SHARED_FLAGS    PMD_SECT_S
#else
#define SHARED_FLAGS    0
#endif

#ifndef CONFIG_ARCH_ROMPGTABLE
/* This table describes how to map a set of 1Mb pages to space the physical
 * address space of the bes2300
 */

const struct section_mapping_s g_section_mapping[] =
{
  /* bes2300 Address Sections Memories */

  /* If CONFIG_ARCH_LOWVECTORS is defined, then the vectors located at the
   * beginning of the .text region must appear at address at the address
   * specified in the VBAR.  There are two ways to accomplish this:
   *
   *   1. By explicitly mapping the beginning of .text region with a page
   *      table entry so that the virtual address zero maps to the beginning
   *      of the .text region.  VBAR == 0x0000:0000.
   *
   *   2. Set the Cortex-A7 VBAR register so that the vector table address
   *      is moved to a location other than 0x0000:0000.
   *
   *      This is the method used by this logic.
   *
   * The system always boots from the memory at address 0x0.  After
   * reset, and until the Remap command is performed, the OCRAM is accessible
   * at address 0x5000 0000.
   *
   * If we are executing from external PSRAM, then a secondary bootloader must
   * have loaded us into PSRAM.  In this case, simply set the VBAR register
   * to the address of the vector table (not necessary at the beginning
   * or PSRAM).
   */

  { PSRAMUHS_BASE,     PSRAMUHS_BASE,     /* psramuhs */
    MMU_MEMFLAGS|SHARED_FLAGS,     _NSECTIONS(DSP_PSRAMUHS_SIZE)
  },

  { DSP_RAM_BASE,     DSP_RAM_BASE,     /* dsp ram */
    MMU_STRONGLY_ORDERED|(1 << PMD_SECT_TEX_SHIFT)|SHARED_FLAGS,     _NSECTIONS(DSP_RAM_SIZE)
  },
  
  { RAM_BASE,     RAM_BASE,     /* mcu ram */
    MMU_STRONGLY_ORDERED|(1 << PMD_SECT_TEX_SHIFT)|SHARED_FLAGS,     _NSECTIONS(RAM_SIZE)
  },

  { DSP_BOOT_REG,     DSP_BOOT_REG,     /* boot reg */
    MMU_IOFLAGS,     1
  },

  { CHIP_MPCORE_VBASE,     CHIP_MPCORE_VBASE,     /* mpcore reg */
    MMU_IOFLAGS,     1
  },

  { DSP_XDMA_BASE,     DSP_XDMA_BASE,     /* xdma reg */
    MMU_IOFLAGS,     1
  },

  { CMU_BASE,     CMU_BASE,     /* ahb0/apb0 reg */
    MMU_IOFLAGS,     4
  },
};

/* The number of entries in the mapping table */

#define NMAPPINGS \
  (sizeof(g_section_mapping) / sizeof(struct section_mapping_s))

const size_t g_num_mappings = NMAPPINGS;

#endif /* CONFIG_ARCH_ROMPGTABLE */
