/* Linker Script for default link */

#include "plat_addr_map.h"
#define IRAM0_0_SEG_BASE (RAMX_BASE)
#define IRAM0_0_SEG_LEN 0x2E0

#define  IRAM0_2_SEG_BASE (IRAM0_0_SEG_BASE+0x00000400)
#define  IRAM0_2_SEG_LEN 0x178

#define IRAM0_3_SEG_BASE (IRAM0_0_SEG_BASE+0x00000578)
#define IRAM0_3_SEG_LEN 0x8

#define IRAM0_4_SEG_BASE (IRAM0_0_SEG_BASE+0x00000580)
#define IRAM0_4_SEG_LEN 0x38

#define IRAM0_5_SEG_BASE (IRAM0_0_SEG_BASE+0x000005B8)
#define IRAM0_5_SEG_LEN 0x8

#define IRAM0_6_SEG_BASE (IRAM0_0_SEG_BASE+0x000005C0)
#define IRAM0_6_SEG_LEN 0x38

#define IRAM0_7_SEG_BASE (IRAM0_0_SEG_BASE+0x000005F8)
#define IRAM0_7_SEG_LEN 0x8

#define IRAM0_8_SEG_BASE (IRAM0_0_SEG_BASE+0x00000600)
#define IRAM0_8_SEG_LEN 0x38

#define IRAM0_9_SEG_BASE (IRAM0_0_SEG_BASE+0x00000638)
#define IRAM0_9_SEG_LEN 0x8

#define IRAM0_10_SEG_BASE (IRAM0_0_SEG_BASE+0x00000640)
#define IRAM0_10_SEG_LEN 0x38

#define IRAM0_11_SEG_BASE (IRAM0_0_SEG_BASE+0x00000678)
#define IRAM0_11_SEG_LEN 0x48

#define IRAM0_12_SEG_BASE (IRAM0_0_SEG_BASE+0x000006C0)
#define IRAM0_12_SEG_LEN 0x38

#define IRAM0_13_SEG_BASE (IRAM0_0_SEG_BASE+0x000006F8)
#define IRAM0_13_SEG_LEN 0x8

#define IRAM0_14_SEG_BASE (IRAM0_0_SEG_BASE+0x00000700)
#define IRAM0_14_SEG_LEN 0x38

#define IRAM0_15_SEG_BASE (IRAM0_0_SEG_BASE+0x00000738)
#define IRAM0_15_SEG_LEN 0x8

#define IRAM0_16_SEG_BASE (IRAM0_0_SEG_BASE+0x00000740)
#define IRAM0_16_SEG_LEN 0x38

#define IRAM0_17_SEG_BASE (IRAM0_0_SEG_BASE+0x00000778)
#define IRAM0_17_SEG_LEN 0x8

#define IRAM0_18_SEG_BASE (IRAM0_0_SEG_BASE+0x00000780)
#define IRAM0_18_SEG_LEN 0x40

#define IRAM0_19_SEG_BASE IRAM0_0_SEG_BASE+0x000007C0
#define IRAM0_19_SEG_LEN (RAMX_SIZE - (IRAM0_19_SEG_BASE - IRAM0_0_SEG_BASE))

#define IRAM_SEG_LEN  RAMX_SIZE

#define DRAM0_0_SEG_BASE (RAM_BASE)
#define DRAM0_0_SEG_LEN  (RAM_SIZE)
MEMORY
{
  iram0_0_seg :       org = IRAM0_0_SEG_BASE, len = IRAM0_0_SEG_LEN
  iram0_2_seg :       org = IRAM0_2_SEG_BASE, len = IRAM0_2_SEG_LEN
  iram0_3_seg :       org = IRAM0_3_SEG_BASE, len = IRAM0_3_SEG_LEN
  iram0_4_seg :       org = IRAM0_4_SEG_BASE, len = IRAM0_4_SEG_LEN
  iram0_5_seg :       org = IRAM0_5_SEG_BASE, len = IRAM0_5_SEG_LEN
  iram0_6_seg :       org = IRAM0_6_SEG_BASE, len = IRAM0_6_SEG_LEN
  iram0_7_seg :       org = IRAM0_7_SEG_BASE, len = IRAM0_7_SEG_LEN
  iram0_8_seg :       org = IRAM0_8_SEG_BASE, len = IRAM0_8_SEG_LEN
  iram0_9_seg :       org = IRAM0_9_SEG_BASE, len = IRAM0_9_SEG_LEN
  iram0_10_seg :      org = IRAM0_10_SEG_BASE, len = IRAM0_10_SEG_LEN
  iram0_11_seg :      org = IRAM0_11_SEG_BASE, len = IRAM0_11_SEG_LEN
  iram0_12_seg :      org = IRAM0_12_SEG_BASE, len = IRAM0_12_SEG_LEN
  iram0_13_seg :      org = IRAM0_13_SEG_BASE, len = IRAM0_13_SEG_LEN
  iram0_14_seg :      org = IRAM0_14_SEG_BASE, len = IRAM0_14_SEG_LEN
  iram0_15_seg :      org = IRAM0_15_SEG_BASE, len = IRAM0_15_SEG_LEN
  iram0_16_seg :      org = IRAM0_16_SEG_BASE, len = IRAM0_16_SEG_LEN
  iram0_17_seg :      org = IRAM0_17_SEG_BASE, len = IRAM0_17_SEG_LEN
  iram0_18_seg :      org = IRAM0_18_SEG_BASE, len = IRAM0_18_SEG_LEN
  iram0_19_seg :      org = IRAM0_19_SEG_BASE, len = IRAM0_19_SEG_LEN
  dram0_0_seg :       org = DRAM0_0_SEG_BASE, len = DRAM0_0_SEG_LEN
#ifdef AON_MAILBOX_BASE
  aon_mbx_seg :       org = AON_MAILBOX_BASE, len = AON_MAILBOX_SIZE
#endif
  srom0_seg :         org = FLASH_BASE, len = FLASH_SIZE
}

PHDRS
{
  iram0_0_phdr PT_LOAD;
  iram0_1_phdr PT_LOAD;
  iram0_2_phdr PT_LOAD;
  iram0_3_phdr PT_LOAD;
  iram0_4_phdr PT_LOAD;
  iram0_5_phdr PT_LOAD;
  iram0_6_phdr PT_LOAD;
  iram0_7_phdr PT_LOAD;
  iram0_8_phdr PT_LOAD;
  iram0_9_phdr PT_LOAD;
  iram0_10_phdr PT_LOAD;
  iram0_11_phdr PT_LOAD;
  iram0_12_phdr PT_LOAD;
  iram0_13_phdr PT_LOAD;
  iram0_14_phdr PT_LOAD;
  iram0_15_phdr PT_LOAD;
  iram0_16_phdr PT_LOAD;
  iram0_17_phdr PT_LOAD;
  iram0_18_phdr PT_LOAD;
  iram0_19_phdr PT_LOAD;
  sram0_phdr PT_LOAD;
  sram0_bss_phdr PT_LOAD;
  dram0_0_phdr PT_LOAD;
  dram0_0_bss_phdr PT_LOAD;
#ifdef AON_MAILBOX_BASE
  aon_mbx_phdr PT_LOAD;
#endif
  srom0_phdr PT_LOAD;
}


/*  Default entry point:  */
ENTRY(_ResetVector)


/*  Memory boundary addresses:  */
_memmap_mem_iram0_start = IRAM0_0_SEG_BASE;
#ifdef MAIN_RAM_USE_TCM
_memmap_mem_iram0_end   = IRAM0_0_SEG_BASE + IRAM_SEG_LEN;
#else
_memmap_mem_iram0_end   = IRAM0_0_SEG_BASE + IRAM_SEG_LEN + HIFI4_MAILBOX_SIZE;
#endif
_memmap_mem_sram_start  = HIFI4_SRAM_BASE;
_memmap_mem_sram_end    = HIFI4_SRAM_BASE + HIFI4_SRAM_SIZE;
_memmap_mem_dram0_start = DRAM0_0_SEG_BASE;
_memmap_mem_dram0_end   = DRAM0_0_SEG_BASE + DRAM0_0_SEG_LEN + HIFI4_MAILBOX_SIZE;
_memmap_mem_srom_start  = FLASH_BASE;
_memmap_mem_srom_end    = FLASH_BASE + FLASH_SIZE;

/*  Memory segment boundary addresses:  */
_memmap_seg_iram0_0_start  = IRAM0_0_SEG_BASE;
_memmap_seg_iram0_0_max    = IRAM0_0_SEG_BASE+IRAM0_0_SEG_LEN;
_memmap_seg_iram0_2_start  = IRAM0_2_SEG_BASE;
_memmap_seg_iram0_2_max    = IRAM0_2_SEG_BASE+IRAM0_2_SEG_LEN;
_memmap_seg_iram0_3_start  = IRAM0_3_SEG_BASE;
_memmap_seg_iram0_3_max    = IRAM0_3_SEG_BASE+IRAM0_3_SEG_LEN;
_memmap_seg_iram0_4_start  = IRAM0_4_SEG_BASE;
_memmap_seg_iram0_4_max    = IRAM0_4_SEG_BASE+IRAM0_4_SEG_LEN;
_memmap_seg_iram0_5_start  = IRAM0_5_SEG_BASE;
_memmap_seg_iram0_5_max    = IRAM0_5_SEG_BASE+IRAM0_5_SEG_LEN;
_memmap_seg_iram0_6_start  = IRAM0_6_SEG_BASE;
_memmap_seg_iram0_6_max    = IRAM0_6_SEG_BASE+IRAM0_6_SEG_LEN;
_memmap_seg_iram0_7_start  = IRAM0_7_SEG_BASE;
_memmap_seg_iram0_7_max    = IRAM0_7_SEG_BASE+IRAM0_7_SEG_LEN;
_memmap_seg_iram0_8_start  = IRAM0_8_SEG_BASE;
_memmap_seg_iram0_8_max    = IRAM0_8_SEG_BASE+IRAM0_8_SEG_LEN;
_memmap_seg_iram0_9_start  = IRAM0_9_SEG_BASE;
_memmap_seg_iram0_9_max    = IRAM0_9_SEG_BASE+IRAM0_9_SEG_LEN;
_memmap_seg_iram0_10_start = IRAM0_10_SEG_BASE;
_memmap_seg_iram0_10_max   = IRAM0_10_SEG_BASE+IRAM0_10_SEG_LEN;
_memmap_seg_iram0_11_start = IRAM0_11_SEG_BASE;
_memmap_seg_iram0_11_max   = IRAM0_11_SEG_BASE+IRAM0_11_SEG_LEN;
_memmap_seg_iram0_12_start = IRAM0_12_SEG_BASE;
_memmap_seg_iram0_12_max   = IRAM0_12_SEG_BASE+IRAM0_12_SEG_LEN;
_memmap_seg_iram0_13_start = IRAM0_13_SEG_BASE;
_memmap_seg_iram0_13_max   = IRAM0_13_SEG_BASE+IRAM0_13_SEG_LEN;
_memmap_seg_iram0_14_start = IRAM0_14_SEG_BASE;
_memmap_seg_iram0_14_max   = IRAM0_14_SEG_BASE+IRAM0_14_SEG_LEN;
_memmap_seg_iram0_15_start = IRAM0_15_SEG_BASE;
_memmap_seg_iram0_15_max   = IRAM0_15_SEG_BASE+IRAM0_15_SEG_LEN;
_memmap_seg_iram0_16_start = IRAM0_16_SEG_BASE;
_memmap_seg_iram0_16_max   = IRAM0_16_SEG_BASE+IRAM0_16_SEG_LEN;
_memmap_seg_iram0_17_start = IRAM0_17_SEG_BASE;
_memmap_seg_iram0_17_max   = IRAM0_17_SEG_BASE+IRAM0_17_SEG_LEN;
_memmap_seg_iram0_18_start = IRAM0_18_SEG_BASE;
_memmap_seg_iram0_18_max   = IRAM0_18_SEG_BASE+IRAM0_18_SEG_LEN;
_memmap_seg_iram0_19_start = IRAM0_19_SEG_BASE;
_memmap_seg_iram0_19_max   = IRAM0_19_SEG_BASE + IRAM0_19_SEG_LEN;
_memmap_seg_sram0_start    = HIFI4_SRAM_BASE;
_memmap_seg_sram0_max      = HIFI4_SRAM_BASE + HIFI4_SRAM_SIZE;
_memmap_seg_dram0_0_start  = DRAM0_0_SEG_BASE;
_memmap_seg_dram0_0_max    = DRAM0_0_SEG_BASE + DRAM0_0_SEG_LEN;
_memmap_seg_srom0_start    = FLASH_BASE;
_memmap_seg_srom0_max      = FLASH_BASE + FLASH_SIZE;

PROVIDE(_memmap_reset_vector = IRAM0_0_SEG_BASE);
PROVIDE(_memmap_vecbase_reset = IRAM0_2_SEG_BASE);
/* Various memory-map dependent cache attribute settings: */
_memmap_cacheattr_wb_base       = 0x00000014;
_memmap_cacheattr_wt_base       = 0x00000034;
_memmap_cacheattr_bp_base       = 0x00000044;
_memmap_cacheattr_unused_mask   = 0xFFFFFF00;
_memmap_cacheattr_wb_trapnull   = 0x44444414;
_memmap_cacheattr_wba_trapnull  = 0x44444414;
_memmap_cacheattr_wbna_trapnull = 0x44444424;
_memmap_cacheattr_wt_trapnull   = 0x44444434;
_memmap_cacheattr_bp_trapnull   = 0x44444444;
_memmap_cacheattr_wb_strict     = 0x00000014;
_memmap_cacheattr_wt_strict     = 0x00000034;
_memmap_cacheattr_bp_strict     = 0x00000044;
_memmap_cacheattr_wb_allvalid   = 0x44444414;
_memmap_cacheattr_wt_allvalid   = 0x44444434;
_memmap_cacheattr_bp_allvalid   = 0x44444444;
_memmap_region_map              = 0x00000003;
PROVIDE(_memmap_cacheattr_reset = _memmap_cacheattr_wb_trapnull);

SECTIONS
{
  .boot_struct (ORIGIN(srom0_seg)) : ALIGN(4)
  {
    KEEP(*(.boot_struct))
    . = ALIGN(4);
  } > srom0_seg :srom0_phdr

  .rom.store : ALIGN(4)
  {
    . = ALIGN(4);
    LONG(_memmap_mem_iram0_start);
    LONG(_memmap_mem_iram0_end);
    LONG(_memmap_mem_dram0_start);
    LONG(_memmap_mem_dram0_end);
    LONG(_memmap_mem_sram_start);
    LONG(_memmap_mem_sram_end);
    LONG(_memmap_mem_srom_start);
    LONG(_memmap_mem_srom_end);
    LONG(_ResetVector_text_start);
    LONG(_ResetVector_text_end);
    LONG(LOADADDR(.ResetVector.text));
    LONG(_ResetHandler_text_start);
    LONG(_ResetHandler_text_end);
    LONG(LOADADDR(.ResetHandler.text));
    LONG(_WindowVectors_text_start);
    LONG(_WindowVectors_text_end);
    LONG(LOADADDR(.WindowVectors.text));
    LONG(_Level2InterruptVector_literal_start);
    LONG(_Level2InterruptVector_literal_end);
    LONG(LOADADDR(.Level2InterruptVector.literal));
    LONG(_Level2InterruptVector_text_start);
    LONG(_Level2InterruptVector_text_end);
    LONG(LOADADDR(.Level2InterruptVector.text));
    LONG(_Level3InterruptVector_literal_start);
    LONG(_Level3InterruptVector_literal_end);
    LONG(LOADADDR(.Level3InterruptVector.literal));
    LONG(_Level3InterruptVector_text_start);
    LONG(_Level3InterruptVector_text_end);
    LONG(LOADADDR(.Level3InterruptVector.text));
    LONG(_Level4InterruptVector_literal_start);
    LONG(_Level4InterruptVector_literal_end);
    LONG(LOADADDR(.Level4InterruptVector.literal));
    LONG(_Level4InterruptVector_text_start);
    LONG(_Level4InterruptVector_text_end);
    LONG(LOADADDR(.Level4InterruptVector.text));
    LONG(_DebugExceptionVector_literal_start);
    LONG(_DebugExceptionVector_literal_end);
    LONG(LOADADDR(.DebugExceptionVector.literal));
    LONG(_DebugExceptionVector_text_start);
    LONG(_DebugExceptionVector_text_end);
    LONG(LOADADDR(.DebugExceptionVector.text));
    LONG(_NMIExceptionVector_literal_start);
    LONG(_NMIExceptionVector_literal_end);
    LONG(LOADADDR(.NMIExceptionVector.literal));
    LONG(_NMIExceptionVector_text_start);
    LONG(_NMIExceptionVector_text_end);
    LONG(LOADADDR(.NMIExceptionVector.text));
    LONG(_KernelExceptionVector_literal_start);
    LONG(_KernelExceptionVector_literal_end);
    LONG(LOADADDR(.KernelExceptionVector.literal));
    LONG(_KernelExceptionVector_text_start);
    LONG(_KernelExceptionVector_text_end);
    LONG(LOADADDR(.KernelExceptionVector.text));
    LONG(_UserExceptionVector_literal_start);
    LONG(_UserExceptionVector_literal_end);
    LONG(LOADADDR(.UserExceptionVector.literal));
    LONG(_UserExceptionVector_text_start);
    LONG(_UserExceptionVector_text_end);
    LONG(LOADADDR(.UserExceptionVector.text));
    LONG(_DoubleExceptionVector_literal_start);
    LONG(_DoubleExceptionVector_literal_end);
    LONG(LOADADDR(.DoubleExceptionVector.literal));
    LONG(_DoubleExceptionVector_text_start);
    LONG(_DoubleExceptionVector_text_end);
    LONG(LOADADDR(.DoubleExceptionVector.text));
    LONG(_text_start);
    LONG(_text_end);
    LONG(LOADADDR(.text));
    LONG(_clib_rodata_start);
    LONG(_clib_rodata_end);
    LONG(LOADADDR(.clib.rodata));
    LONG(_rtos_rodata_start);
    LONG(_rtos_rodata_end);
    LONG(LOADADDR(.rtos.rodata));
    LONG(_rodata_start);
    LONG(_rodata_end);
    LONG(LOADADDR(.rodata));
    LONG(_clib_data_start);
    LONG(_clib_data_end);
    LONG(LOADADDR(.clib.data));
    LONG(_clib_percpu_data_start);
    LONG(_clib_percpu_data_end);
    LONG(LOADADDR(.clib.percpu.data));
    LONG(_rtos_percpu_data_start);
    LONG(_rtos_percpu_data_end);
    LONG(LOADADDR(.rtos.percpu.data));
    LONG(_rtos_data_start);
    LONG(_rtos_data_end);
    LONG(LOADADDR(.rtos.data));
    LONG(_data_start);
    LONG(_data_end);
    LONG(LOADADDR(.data));
#ifdef AON_MAILBOX_BASE
    LONG(__aon_mbx_data_start__);
    LONG(__aon_mbx_data_end__);
    LONG(LOADADDR(.aon_mbx_data));
#endif
    LONG(0);
    _memmap_seg_srom0_end = ALIGN(0x8);
    . = ALIGN (8);
  } >srom0_seg :srom0_phdr

  /* _memmap_mem_srom_max = ABSOLUTE(.); */

  .ResetVector.text : AT(LOADADDR(.rom.store) + ((SIZEOF(.rom.store) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _ResetVector_text_start = ABSOLUTE(.);
    KEEP (*(.ResetVector.text))
    . = ALIGN (4);
    _ResetVector_text_end = ABSOLUTE(.);
  } >iram0_0_seg :iram0_0_phdr

  .ResetHandler.text : AT(LOADADDR(.ResetVector.text) + (ADDR(.ResetHandler.text) - ADDR(.ResetVector.text))) ALIGN(4)
  {
    _ResetHandler_text_start = ABSOLUTE(.);
    *(.ResetHandler.literal .ResetHandler.text)
    . = ALIGN (4);
    KEEP (*(.WakeupVector.text))
    _ResetHandler_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_0_end = ALIGN(0x8);
  } >iram0_0_seg :iram0_0_phdr


  .WindowVectors.text : AT(LOADADDR(.ResetHandler.text) + (ADDR(.WindowVectors.text) - ADDR(.ResetHandler.text))) ALIGN(4)
  {
    _WindowVectors_text_start = ABSOLUTE(.);
    KEEP (*(.WindowVectors.text))
    . = ALIGN (4);
    _WindowVectors_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_2_end = ALIGN(0x8);
  } >iram0_2_seg :iram0_2_phdr


  .Level2InterruptVector.literal : AT(LOADADDR(.WindowVectors.text) + ((SIZEOF(.WindowVectors.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level2InterruptVector_literal_start = ABSOLUTE(.);
    *(.Level2InterruptVector.literal)
    . = ALIGN (4);
    _Level2InterruptVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_3_end = ALIGN(0x8);
  } >iram0_3_seg :iram0_3_phdr


  .Level2InterruptVector.text : AT(LOADADDR(.Level2InterruptVector.literal) + ((SIZEOF(.Level2InterruptVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level2InterruptVector_text_start = ABSOLUTE(.);
    KEEP (*(.Level2InterruptVector.text))
    . = ALIGN (4);
    _Level2InterruptVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_4_end = ALIGN(0x8);
  } >iram0_4_seg :iram0_4_phdr


  .Level3InterruptVector.literal : AT(LOADADDR(.Level2InterruptVector.text) + ((SIZEOF(.Level2InterruptVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level3InterruptVector_literal_start = ABSOLUTE(.);
    *(.Level3InterruptVector.literal)
    . = ALIGN (4);
    _Level3InterruptVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_5_end = ALIGN(0x8);
  } >iram0_5_seg :iram0_5_phdr


  .Level3InterruptVector.text : AT(LOADADDR(.Level3InterruptVector.literal) + ((SIZEOF(.Level3InterruptVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level3InterruptVector_text_start = ABSOLUTE(.);
    KEEP (*(.Level3InterruptVector.text))
    . = ALIGN (4);
    _Level3InterruptVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_6_end = ALIGN(0x8);
  } >iram0_6_seg :iram0_6_phdr


  .Level4InterruptVector.literal : AT(LOADADDR(.Level3InterruptVector.text) + ((SIZEOF(.Level3InterruptVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level4InterruptVector_literal_start = ABSOLUTE(.);
    *(.Level4InterruptVector.literal)
    . = ALIGN (4);
    _Level4InterruptVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_7_end = ALIGN(0x8);
  } >iram0_7_seg :iram0_7_phdr


  .Level4InterruptVector.text : AT(LOADADDR(.Level4InterruptVector.literal) + ((SIZEOF(.Level4InterruptVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level4InterruptVector_text_start = ABSOLUTE(.);
    KEEP (*(.Level4InterruptVector.text))
    . = ALIGN (4);
    _Level4InterruptVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_8_end = ALIGN(0x8);
  } >iram0_8_seg :iram0_8_phdr


  .DebugExceptionVector.literal : AT(LOADADDR(.Level4InterruptVector.text) + ((SIZEOF(.Level4InterruptVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DebugExceptionVector_literal_start = ABSOLUTE(.);
    *(.DebugExceptionVector.literal)
    . = ALIGN (4);
    _DebugExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_9_end = ALIGN(0x8);
  } >iram0_9_seg :iram0_9_phdr


  .DebugExceptionVector.text : AT(LOADADDR(.DebugExceptionVector.literal) + ((SIZEOF(.DebugExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DebugExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.DebugExceptionVector.text))
    . = ALIGN (4);
    _DebugExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_10_end = ALIGN(0x8);
  } >iram0_10_seg :iram0_10_phdr


  .NMIExceptionVector.literal : AT(LOADADDR(.DebugExceptionVector.text) + ((SIZEOF(.DebugExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _NMIExceptionVector_literal_start = ABSOLUTE(.);
    *(.NMIExceptionVector.literal)
    . = ALIGN (4);
    _NMIExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_11_end = ALIGN(0x8);
  } >iram0_11_seg :iram0_11_phdr


  .NMIExceptionVector.text : AT(LOADADDR(.NMIExceptionVector.literal) + ((SIZEOF(.NMIExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _NMIExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.NMIExceptionVector.text))
    . = ALIGN (4);
    _NMIExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_12_end = ALIGN(0x8);
  } >iram0_12_seg :iram0_12_phdr


  .KernelExceptionVector.literal : AT(LOADADDR(.NMIExceptionVector.text) + ((SIZEOF(.NMIExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _KernelExceptionVector_literal_start = ABSOLUTE(.);
    *(.KernelExceptionVector.literal)
    . = ALIGN (4);
    _KernelExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_13_end = ALIGN(0x8);
  } >iram0_13_seg :iram0_13_phdr


  .KernelExceptionVector.text : AT(LOADADDR(.KernelExceptionVector.literal) + ((SIZEOF(.KernelExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _KernelExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.KernelExceptionVector.text))
    . = ALIGN (4);
    _KernelExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_14_end = ALIGN(0x8);
  } >iram0_14_seg :iram0_14_phdr


  .UserExceptionVector.literal : AT(LOADADDR(.KernelExceptionVector.text) + ((SIZEOF(.KernelExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _UserExceptionVector_literal_start = ABSOLUTE(.);
    *(.UserExceptionVector.literal)
    . = ALIGN (4);
    _UserExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_15_end = ALIGN(0x8);
  } >iram0_15_seg :iram0_15_phdr


  .UserExceptionVector.text : AT(LOADADDR(.UserExceptionVector.literal) + ((SIZEOF(.UserExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _UserExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.UserExceptionVector.text))
    . = ALIGN (4);
    _UserExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_16_end = ALIGN(0x8);
  } >iram0_16_seg :iram0_16_phdr


  .DoubleExceptionVector.literal : AT(LOADADDR(.UserExceptionVector.text) + ((SIZEOF(.UserExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DoubleExceptionVector_literal_start = ABSOLUTE(.);
    *(.DoubleExceptionVector.literal)
    . = ALIGN (4);
    _DoubleExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_iram0_17_end = ALIGN(0x8);
  } >iram0_17_seg :iram0_17_phdr


  .DoubleExceptionVector.text : AT(LOADADDR(.DoubleExceptionVector.literal) + ((SIZEOF(.DoubleExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DoubleExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.DoubleExceptionVector.text))
    . = ALIGN (4);
    _DoubleExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_18_end = ALIGN(0x8);
  } >iram0_18_seg :iram0_18_phdr

  .text : AT(LOADADDR(.DoubleExceptionVector.text) + ((SIZEOF(.DoubleExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _text_start = ABSOLUTE(.);

    _clib_text_start = ABSOLUTE(.);
    *(.clib.literal .clib.text)
    *(.itcm_text*)
    . = ALIGN (4);
    _clib_text_end = ABSOLUTE(.);

    _rtos_text_start = ABSOLUTE(.);
    *(.rtos.literal .rtos.text)
    . = ALIGN (4);
    _rtos_text_end = ABSOLUTE(.);

    _stext = .;
    *(.entry.text)
    *(.init.literal)
    KEEP(*(.init))
    *(.literal.sort.* SORT(.text.sort.*))
    KEEP (*(.literal.keepsort.* SORT(.text.keepsort.*) .literal.keep.* .text.keep.* .literal.*personality* .text.*personality*))
    *(.literal .text .literal.* .text.* .stub .gnu.warning .gnu.linkonce.literal.* .gnu.linkonce.t.*.literal .gnu.linkonce.t.*)
    *(.fini.literal)
    KEEP(*(.fini))
    *(.gnu.version)
    . = ALIGN (4);
    _etext = .;

    _text_end = ABSOLUTE(.);
    _memmap_seg_iram0_19_end = ALIGN(0x8);
  } >iram0_19_seg :iram0_19_phdr

  _memmap_mem_iram0_max = ABSOLUTE(.);

  __used_sram = _rtos_text_end - ORIGIN(iram0_0_seg);
  __free_iram = IRAM_SEG_LEN - __used_sram;

  __aon_mbx_data_start_load__ = LOADADDR(.text) + ((SIZEOF(.text) + 3) & 0xFFFFFFFC);

#ifdef AON_MAILBOX_BASE
  .aon_mbx_data : AT (__aon_mbx_data_start_load__)
  {
    __aon_mbx_data_start__ = .;
    *(.aon_mbx_data*)
    . = ALIGN(4);
    __aon_mbx_data_end__ = .;
  } >aon_mbx_seg :aon_mbx_phdr

  __aon_mbx_data_end_load__ = __aon_mbx_data_start_load__ + SIZEOF(.aon_mbx_data);

  .aon_mbx_bss (NOLOAD) :
  {
    __aon_mbx_bss_start__ = .;
    *(.aon_mbx_bss*)
    . = ALIGN(4);
    __aon_mbx_bss_end__ = .;
    *(.aon_mbx_buf*);
    . = ALIGN(4);
  } >aon_mbx_seg :aon_mbx_phdr

  __aon_mbx_heap_start__ = .;
  __aon_mbx_heap_end__ = ORIGIN(aon_mbx_seg) + LENGTH(aon_mbx_seg);
  __aon_mbx_heap_size__ = __aon_mbx_heap_end__ - __aon_mbx_heap_start__;
#else
  __aon_mbx_data_end_load__ = __aon_mbx_data_start_load__;
#endif

#ifdef MAIN_RAM_USE_TCM
  __dram_data_start__ = ALIGN(DRAM0_0_SEG_BASE, 32);
#else
  __dram_data_start__ = ALIGN(RAM_TO_RAMX(_rtos_text_end), 32);
#endif

  .bss (__dram_data_start__) (NOLOAD) : ALIGN(8)
  {
    . = ALIGN (8);
    _bss_start = ABSOLUTE(.);
    *(.dynsbss)
    *(.sbss)
    *(.sbss.*)
    *(.gnu.linkonce.sb.*)
    *(.scommon)
    *(.sbss2)
    *(.sbss2.*)
    *(.gnu.linkonce.sb2.*)
    *(.dynbss)
    *(.bss)
    *(SORT(.bss.sort.*))
    KEEP (*(SORT(.bss.keepsort.*) .bss.keep.*))
    *(.bss.*)
    *(.gnu.linkonce.b.*)
    *(COMMON)
    *(.clib.bss)
    *(.clib.percpu.bss)
    *(.rtos.percpu.bss)
    *(.rtos.bss)
    . = ALIGN (8);
    _bss_end = ABSOLUTE(.);
    _memmap_seg_sram0_end = ALIGN(0x8);
  } >dram0_0_seg :dram0_0_bss_phdr

  _memmap_mem_sram_max = ABSOLUTE(.);

  .dtcm.bss (NOLOAD) :
  {
    . = ALIGN (8);
    _dtcm_bss_start = ABSOLUTE(.);
    *(.dtcm.bss.*)
    . = ALIGN (8);
    _dtcm_bss_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_bss_phdr

  .clib.rodata : AT(__aon_mbx_data_end_load__) ALIGN(4)
  {
    _clib_rodata_start = ABSOLUTE(.);
    *(.clib.rodata)
    . = ALIGN (4);
    _clib_rodata_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .rtos.rodata : AT(LOADADDR(.clib.rodata) + (ADDR(.rtos.rodata) - ADDR(.clib.rodata))) ALIGN(4)
  {
    _rtos_rodata_start = ABSOLUTE(.);
    *(.rtos.rodata)
    . = ALIGN (4);
    _rtos_rodata_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .rodata : AT(LOADADDR(.rtos.rodata) + (ADDR(.rodata) - ADDR(.rtos.rodata))) ALIGN(4)
  {
    _rodata_start = ABSOLUTE(.);
    *(.rodata)
    *(SORT(.rodata.sort.*))
    KEEP (*(SORT(.rodata.keepsort.*) .rodata.keep.*))
    *(.rodata.*)
    *(.gnu.linkonce.r.*)
    *(.rodata1)
    __XT_EXCEPTION_TABLE__ = ABSOLUTE(.);
    KEEP (*(.xt_except_table))
    KEEP (*(.gcc_except_table))
    *(.gnu.linkonce.e.*)
    *(.gnu.version_r)
    KEEP (*(.eh_frame))
    /*  C++ constructor and destructor tables, properly ordered:  */
    KEEP (*crtbegin.o(.ctors))
    KEEP (*(EXCLUDE_FILE (*crtend.o) .ctors))
    KEEP (*(SORT(.ctors.*)))
    KEEP (*(.ctors))
    KEEP (*crtbegin.o(.dtors))
    KEEP (*(EXCLUDE_FILE (*crtend.o) .dtors))
    KEEP (*(SORT(.dtors.*)))
    KEEP (*(.dtors))
    /*  C++ exception handlers table:  */
    __XT_EXCEPTION_DESCS__ = ABSOLUTE(.);
    *(.xt_except_desc)
    *(.gnu.linkonce.h.*)
    __XT_EXCEPTION_DESCS_END__ = ABSOLUTE(.);
    *(.xt_except_desc_end)
    *(.dynamic)
    *(.gnu.version_d)
    . = ALIGN(4);		/* this table MUST be 4-byte aligned */
    _bss_table_start = ABSOLUTE(.);
    LONG(_bss_start)
    LONG(_bss_end)
    LONG(_dtcm_bss_start)
    LONG(_dtcm_bss_end)
#ifdef AON_MAILBOX_BASE
    LONG(__aon_mbx_bss_start__)
    LONG(__aon_mbx_bss_end__)
#endif
    _bss_table_end = ABSOLUTE(.);
    . = ALIGN (4);
      __rpc_bth_dsp_cmd_table_start = ABSOLUTE(.);
    KEEP(*(.rpc_bth_dsp_cmd_table))
    . = ALIGN(4);
    __rpc_bth_dsp_cmd_table_end = ABSOLUTE(.);
      __rpc_m55_dsp_cmd_table_start = ABSOLUTE(.);
    KEEP(*(.rpc_m55_dsp_cmd_table))
    . = ALIGN(4);
    __rpc_m55_dsp_cmd_table_end = ABSOLUTE(.);
#include "../../module_register_tables.x"
    _rodata_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .clib.data : AT(LOADADDR(.rodata) + (ADDR(.clib.data) - ADDR(.rodata))) ALIGN(4)
  {
    _clib_data_start = ABSOLUTE(.);
    *(.clib.data)
    . = ALIGN (4);
    _clib_data_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .clib.percpu.data : AT(LOADADDR(.clib.data) + (ADDR(.clib.percpu.data) - ADDR(.clib.data))) ALIGN(4)
  {
    _clib_percpu_data_start = ABSOLUTE(.);
    *(.clib.percpu.data)
    . = ALIGN (4);
    _clib_percpu_data_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .rtos.percpu.data : AT(LOADADDR(.clib.percpu.data) + (ADDR(.rtos.percpu.data) - ADDR(.clib.percpu.data))) ALIGN(4)
  {
    _rtos_percpu_data_start = ABSOLUTE(.);
    *(.rtos.percpu.data)
    . = ALIGN (4);
    _rtos_percpu_data_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .rtos.data : AT(LOADADDR(.rtos.percpu.data) + (ADDR(.rtos.data) - ADDR(.rtos.percpu.data))) ALIGN(4)
  {
    _rtos_data_start = ABSOLUTE(.);
    *(.rtos.data)
    . = ALIGN (4);
    _rtos_data_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .data : AT(LOADADDR(.rtos.data) + (ADDR(.data) - ADDR(.rtos.data))) ALIGN(4)
  {
    _data_start = ABSOLUTE(.);
    *(.data)
    *(SORT(.data.sort.*))
    KEEP (*(SORT(.data.keepsort.*) .data.keep.*))
    *(.data.*)
    *(.dtcm.data.*)
    *(.gnu.linkonce.d.*)
    KEEP(*(.gnu.linkonce.d.*personality*))
    *(.data1)
    *(.sdata)
    *(.sdata.*)
    *(.gnu.linkonce.s.*)
    *(.sdata2)
    *(.sdata2.*)
    *(.gnu.linkonce.s2.*)
    KEEP(*(.jcr))
    *(__llvm_prf_cnts)
    *(__llvm_prf_data)
    *(__llvm_prf_vnds)
    . = ALIGN (4);
#ifndef SUBSYS_FLASH_BOOT
    /* Must be the last content in .data */
    . = ALIGN (0x10);
    __boot_struct_build_info = ABSOLUTE(. - _data_start + LOADADDR(.data));
    KEEP(*(.build_info))
    . = ALIGN(4);
#endif
#ifdef OPENAMP_ENABLE
    . = ALIGN(8);
    __resource_table_start__ = .;
    KEEP(*(.resource_table*))
    __resource_table_end__ = .;
#endif
    _data_end = ABSOLUTE(.);
    _end = ALIGN(0x8);
    PROVIDE(end = ALIGN(0x8));
    _stack_sentry = ALIGN(0x8);
    _memmap_seg_dram0_0_end = ALIGN(0x8);
  } >dram0_0_seg :dram0_0_phdr

  __used_dram =  _memmap_seg_dram0_0_end - ORIGIN(dram0_0_seg);
  __free_dram = DRAM0_0_SEG_LEN - __used_dram;

  PROVIDE(__stack = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg));
  _heap_sentry = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg);
  _memmap_mem_dram0_max = ABSOLUTE(.);

  .flash_text LOADADDR(.data) + SIZEOF(.data) :
  {
    _flash_text_start = ABSOLUTE(.);
    *(.flash_text*)
    . = ALIGN(4);
    _flash_text_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr

  .flash_rodata  LOADADDR(.flash_text) + SIZEOF(.flash_text): ALIGN(4)
  {
    _flash_rodata_start = ABSOLUTE(.);
    *(.flash_rodata*)
    . = ALIGN(4);
    _flash_rodata_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr

  _memmap_mem_srom_max = ABSOLUTE(.);

  .rom_store_end ADDR(.flash_rodata) + SIZEOF(.flash_rodata) :
  {
    ASSERT(ADDR(.flash_rodata) + SIZEOF(.flash_rodata) <= _memmap_seg_srom0_max, "Insufficient ROM space");
  } >srom0_seg :srom0_phdr

#ifdef SUBSYS_FLASH_BOOT
  .build_info (.) :
  {
    . = ALIGN(0x10);
    __boot_struct_build_info = ABSOLUTE(. - ADDR(.build_info) + LOADADDR(.build_info));
    KEEP(*(.build_info))
    . = ALIGN(4);
  } > srom0_seg :srom0_phdr =0x00000000
#endif

  /* The following section MUST be the last loaded section */
  .code_start_addr (.) :
  {
    LONG(0);
    LONG(0xBE57341D);
    LONG(ABSOLUTE(ORIGIN(srom0_seg)));
  } > srom0_seg

  .debug  0 :  { *(.debug) }
  .line  0 :  { *(.line) }
  .debug_srcinfo  0 :  { *(.debug_srcinfo) }
  .debug_sfnames  0 :  { *(.debug_sfnames) }
  .debug_aranges  0 :  { *(.debug_aranges) }
  .debug_ranges   0 :  { *(.debug_ranges) }
  .debug_pubnames  0 :  { *(.debug_pubnames) }
  .debug_info  0 :  { *(.debug_info) }
  .debug_abbrev  0 :  { *(.debug_abbrev) }
  .debug_line  0 :  { *(.debug_line) }
  .debug_frame  0 :  { *(.debug_frame) }
  .debug_str  0 :  { *(.debug_str) }
  .debug_loc  0 :  { *(.debug_loc) }
  .debug_macinfo  0 :  { *(.debug_macinfo) }
  .debug_weaknames  0 :  { *(.debug_weaknames) }
  .debug_funcnames  0 :  { *(.debug_funcnames) }
  .debug_typenames  0 :  { *(.debug_typenames) }
  .debug_varnames  0 :  { *(.debug_varnames) }
  .xt.insn 0 :
  {
    KEEP (*(.xt.insn))
    KEEP (*(.gnu.linkonce.x.*))
  }
  .xt.prop 0 :
  {
    KEEP (*(.xt.prop))
    KEEP (*(.xt.prop.*))
    KEEP (*(.gnu.linkonce.prop.*))
  }
  .xt.lit 0 :
  {
    KEEP (*(.xt.lit))
    KEEP (*(.xt.lit.*))
    KEEP (*(.gnu.linkonce.p.*))
  }
  .xtensa.info 0 :
  {
    KEEP (*(.xtensa.info))
  }
  .debug.xt.callgraph 0 :
  {
    KEEP (*(.debug.xt.callgraph .debug.xt.callgraph.* .gnu.linkonce.xt.callgraph.*))
  }
  .comment 0 :
  {
    KEEP(*(.comment))
  }
  .note.GNU-stack 0 :
  {
    *(.note.GNU-stack)
  }
}

