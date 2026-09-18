/* Linker Script for default link */

#include "plat_addr_map.h"

#define IRAM0_0_SEG_BASE  (RAMX_BASE)
#define IRAM0_0_SEG_LEN   0x2E0

#define IRAM0_2_SEG_BASE  (IRAM0_0_SEG_BASE+0x00000400)
#define IRAM0_2_SEG_LEN   (RAMX_SIZE-0x00000400)

#define IRAM_SEG_LEN      (RAMX_SIZE)

#define DRAM0_0_SEG_BASE  (RAM_BASE)
#define DRAM0_0_SEG_LEN   (RAM_SIZE)
MEMORY
{
  iram0_0_seg :       org = IRAM0_0_SEG_BASE, len = IRAM0_0_SEG_LEN
  iram0_2_seg :       org = IRAM0_2_SEG_BASE, len = IRAM0_2_SEG_LEN
  dram0_0_seg :       org = DRAM0_0_SEG_BASE, len = DRAM0_0_SEG_LEN
#ifdef AON_MAILBOX_BASE
  aon_mbx_seg :       org = AON_MAILBOX_BASE, len = AON_MAILBOX_SIZE
#endif
#if defined(RAM_EXTRA0_SIZE) && (RAM_EXTRA0_SIZE > 0)
  ram_extra0_seg :    org = RAM_EXTRA0_BASE,  len = RAM_EXTRA0_SIZE
#endif
  srom0_seg :         org = FLASH_BASE, len = FLASH_SIZE
}

PHDRS
{
  iram0_0_phdr PT_LOAD;
  iram0_2_phdr PT_LOAD;
  iram0_3_phdr PT_LOAD;
  sram0_phdr PT_LOAD;
  sram0_bss_phdr PT_LOAD;
  dram0_0_phdr PT_LOAD;
  dram0_0_bss_phdr PT_LOAD;
#ifdef AON_MAILBOX_BASE
  aon_mbx_phdr PT_LOAD;
#endif
#if defined(RAM_EXTRA0_SIZE) && (RAM_EXTRA0_SIZE > 0)
  ram_extra0_text_data_phdr PT_LOAD;
  ram_extra0_bss_phdr PT_LOAD;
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
    LONG(_ResetVector_text_start);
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
    LONG(_vector_text_start);
    LONG(_vector_text_end);
    LONG(LOADADDR(.Vector.text));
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
    LONG(__ram_extra0_text_data_start__);
    LONG(__ram_extra0_text_data_end__);
    LONG(__ram_extra0_text_data_start_flash__);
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


  .Vector.text : AT(LOADADDR(.ResetHandler.text) + (ADDR(.Vector.text) - ADDR(.ResetHandler.text))) ALIGN(4)
  {
    /* ################## exception and interrupt entry text ################### */
    _vector_text_start = ABSOLUTE(.);
    . = WINDOW_VECTORS_OFFSET;
    KEEP (*(.WindowVectors.text));
    . = ALIGN(4);
    KEEP (*(.Level2InterruptVector.literal));
    . = LEVEL2_INTERRUPT_VECTOR_OFFSET;
    KEEP (*(.Level2InterruptVector.text));
    . = ALIGN(4);
    KEEP (*(.Level3InterruptVector.literal));
    . = LEVEL3_INTERRUPT_VECTOR_OFFSET;
    KEEP (*(.Level3InterruptVector.text));
#if (DEBUG_EXCEPTION_VECTOR_OFFSET != LEVEL4_INTERRUPT_VECTOR_OFFSET)
    . = ALIGN(4);
    KEEP (*(.Level4InterruptVector.literal));
    . = LEVEL4_INTERRUPT_VECTOR_OFFSET;
    KEEP (*(.Level4InterruptVector.text));
#endif
    . = ALIGN(4);
    KEEP (*(.DebugExceptionVector.literal));
    . = DEBUG_EXCEPTION_VECTOR_OFFSET;
    KEEP (*(.DebugExceptionVector.text));
    /* block nuttx nmi vector */
    /* KEEP (*(.nmi_vector.literal)); */
    /* use sdk nmi vector */
    . = ALIGN(4);
    KEEP (*(.NMIExceptionVector.literal));
    /* block nuttx nmi vector */
    /* KEEP (*(.nmi_vector.text)); */
    /* use sdk nmi vector */
    . = NMI_EXCEPTION_VECTOR_OFFSET;
    KEEP (*(.NMIExceptionVector.text));
    . = ALIGN(4);
    KEEP (*(.KernelExceptionVector.literal));
    . = KERNEL_EXCEPTION_VECTOR_OFFSET;
    KEEP (*(.KernelExceptionVector.text));
    . = ALIGN(4);
    KEEP (*(.UserExceptionVector.literal));
    . = USER_EXCEPTION_VECTOR_OFFSET;
    KEEP (*(.UserExceptionVector.text));
    . = ALIGN(4);
    KEEP (*(.DoubleExceptionVector.literal));
    . = DOUBLE_EXCEPTION_VECTOR_OFFSET;
    KEEP (*(.DoubleExceptionVector.text));
    . = ALIGN(4);

    _vector_text_end = ABSOLUTE(.);
  } >iram0_2_seg :iram0_2_phdr

  .text : AT(LOADADDR(.Vector.text) + ((SIZEOF(.Vector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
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
    *(.literal .text)
    *(.literal.* .text.*)
    *(.stub)
    *(.gnu.warning)
    *(.gnu.linkonce.literal.*)
    *(.gnu.linkonce.t.*.literal)
    *(.gnu.linkonce.t.*)
    *(.fini.literal)
    KEEP(*(.fini))
    *(.gnu.version)
    . = ALIGN (4);
    _etext = .;

    _text_end = ABSOLUTE(.);
    _memmap_seg_iram0_19_end = ALIGN(0x8);
  } >iram0_2_seg :iram0_3_phdr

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
#ifdef OPENAMP_ENABLE
    . = ALIGN(8);
    __resource_table_start__ = .;
    KEEP(*(.resource_table*))
    __resource_table_end__ = .;
#endif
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
    LONG(__ram_extra0_bss_start__)
    LONG(__ram_extra0_bss_end__)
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
#ifndef AON_MAILBOX_BASE
#ifdef OPENAMP_ENABLE
    . = ALIGN(8);
    __resource_table_start__ = .;
    KEEP(*(.resource_table*))
    __resource_table_end__ = .;
#endif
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

  __ram_extra0_text_data_start_flash__ = LOADADDR(.data) + ((SIZEOF(.data) + 3) & 0xFFFFFFFC);

#if defined(RAM_EXTRA0_SIZE) && (RAM_EXTRA0_SIZE > 0)
  .ram_extra0_text_data : AT(__ram_extra0_text_data_start_flash__)
  {
    __ram_extra0_text_data_start__ = ABSOLUTE(.);
    *(.ram_extra0_text*)
    . = ALIGN(4);
    *(.ram_extra0_rodata*)
    . = ALIGN(4);
    *(.ram_extra0_data*)
    . = ALIGN(4);
    __ram_extra0_text_data_end__ = ABSOLUTE(.);
  } >ram_extra0_seg :ram_extra0_text_data_phdr

  __ram_extra0_text_data_end_flash__ = __ram_extra0_text_data_start_flash__ + SIZEOF(.ram_extra0_text_data);

  .ram_extra0_bss (NOLOAD) :
  {
    . = ALIGN(8);
    __ram_extra0_bss_start__ = ABSOLUTE(.);
    *(.ram_extra0_bss*)
    . = ALIGN(8);
    __ram_extra0_bss_end__ = ABSOLUTE(.);
  } >ram_extra0_seg :ram_extra0_bss_phdr

  __ram_extra0_top = ORIGIN(ram_extra0_seg) + LENGTH(ram_extra0_seg);
  __free_ram_extra0 = __ram_extra0_top - __ram_extra0_bss_end__;
#else
  __ram_extra0_text_data_start__ = 0;
  __ram_extra0_text_data_end__ = 0;
  __ram_extra0_bss_start__ = 0;
  __ram_extra0_bss_end__ = 0;
  __ram_extra0_text_data_end_flash__ = __ram_extra0_text_data_start_flash__;
#endif

  .flash_text __ram_extra0_text_data_end_flash__ :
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

