/* Linker Script for default link */

#include "plat_addr_map.h"

#if defined(__NuttX__)
#include "nuttx/config.h"
#define STACK_SECTION_SIZE			CONFIG_IDLETHREAD_STACKSIZE
#endif

#ifndef STACK_SECTION_SIZE
#define STACK_SECTION_SIZE			0x1100
#endif

#define IRAM0_0_SEG_BASE  (HIFI4_ITCM_BASE)
#define IRAM0_0_SEG_LEN   (HIFI4_ITCM_SIZE)

#define DRAM0_0_SEG_BASE  (HIFI4_DTCM_BASE)
#define DRAM0_0_SEG_LEN   (HIFI4_DTCM_SIZE - HIFI4_MAILBOX_SIZE)

#define SRAM0_0_SEG_BASE  (HIFI4_SRAM_BASE)
#define SRAM0_0_SEG_LEN   (HIFI4_SRAM_SIZE)

/* The data segment and bss segment in psram are actually placed after code_start_addr,
 so the following "#define PSRAM_RAM_BASE" just indicate the full psram range */
#define PSRAM_ROM_BASE (HIFI4_PSRAM_BASE)
#ifdef FLASH_IMAGE_SIZE
#define PSRAM_ROM_SIZE FLASH_IMAGE_SIZE
#else
#define PSRAM_ROM_SIZE HIFI4_PSRAM_SIZE
#endif
#define PSRAM_RAM_BASE (HIFI4_PSRAM_BASE)
#define PSRAM_RAM_SIZE (HIFI4_PSRAM_SIZE)

#if (HIFI4_ITCM_SIZE == 0) && (HIFI4_PSRAM_BASE == HIFI4_SRAM_BASE) && (HIFI4_PSRAM_SIZE <= HIFI4_SRAM_SIZE)
#define HIFI4_SYSRAM_COMPACT_LAYOUT
#endif

#if (HIFI4_ITCM_SIZE > 0)
#define EXCEPTION_VECTOR_ALIGN_SIZE (0x4)
#else
#define EXCEPTION_VECTOR_ALIGN_SIZE (0x400)
#endif

MEMORY
{
  iram0_0_seg :       org = IRAM0_0_SEG_BASE, len = IRAM0_0_SEG_LEN
  dram0_0_seg :       org = DRAM0_0_SEG_BASE, len = DRAM0_0_SEG_LEN
  srom0_seg :         org = PSRAM_ROM_BASE, len = PSRAM_ROM_SIZE
  psram_seg :         org = PSRAM_RAM_BASE, len = PSRAM_RAM_SIZE
#ifdef AON_MAILBOX_BASE
  aon_mbx_seg :       org = AON_MAILBOX_BASE, len = AON_MAILBOX_SIZE
#endif
}


#if (HIFI4_ITCM_SIZE > 0)
REGION_ALIAS("vector_test_seg", iram0_0_seg);
REGION_ALIAS("kernel_test_seg", iram0_0_seg);
#else
REGION_ALIAS("vector_test_seg", srom0_seg);
REGION_ALIAS("kernel_test_seg", srom0_seg);
#endif

PHDRS
{
  iram0_0_phdr PT_LOAD;
  iram0_19_phdr PT_LOAD;
  dram0_0_phdr PT_LOAD;
  dram0_1_phdr PT_LOAD;
  dram0_0_bss_phdr PT_LOAD;
  srom0_phdr PT_LOAD;
  ipsram_text_phdr PT_LOAD;
  ipsram_rodata_phdr PT_LOAD;
  dpsram_data_phdr PT_LOAD;
  dpsram_bss_phdr PT_LOAD;
  dpsram_other_phdr PT_LOAD;
  dsram_rodata_phdr PT_LOAD;
  aon_mbx_phdr PT_LOAD;
}


/*  Default entry point:  */
ENTRY(_ResetVector)


/*  Memory boundary addresses:  */
_memmap_mem_iram0_start = IRAM0_0_SEG_BASE;
_memmap_mem_iram0_end   = IRAM0_0_SEG_BASE + IRAM0_0_SEG_LEN;
_memmap_mem_sram_start  = SRAM0_0_SEG_BASE;
_memmap_mem_sram_end    = SRAM0_0_SEG_BASE + SRAM0_0_SEG_LEN;
_memmap_mem_dram0_start = DRAM0_0_SEG_BASE;
_memmap_mem_dram0_end   = DRAM0_0_SEG_BASE + DRAM0_0_SEG_LEN + HIFI4_MAILBOX_SIZE;
_memmap_mem_srom_start  = PSRAM_ROM_BASE;
_memmap_mem_srom_end    = PSRAM_ROM_BASE + PSRAM_ROM_SIZE;

PROVIDE(_memmap_reset_vector = _reset_vector_text_start);
PROVIDE(_memmap_vecbase_reset = _exce_vector_start);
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
    LONG(_reset_vector_text_start);
    LONG(_memmap_mem_iram0_start);
    LONG(_memmap_mem_iram0_end);
    LONG(_memmap_mem_dram0_start);
    LONG(_memmap_mem_dram0_end);
    LONG(_memmap_mem_sram_start);
    LONG(_memmap_mem_sram_end);
    LONG(_memmap_mem_srom_start);
    LONG(_memmap_mem_srom_end);
    _rom_store_table = .;
#if (HIFI4_ITCM_SIZE > 0)
    /* if hifi use itcm, copy this section to tcm */
    LONG(_vector_text_start);
    LONG(_vector_text_end);
    LONG(LOADADDR(.Vector.text));
    LONG(_kernel_text_start);
    LONG(_kernel_text_end);
    LONG(_kernel_text_start_flash);
#endif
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
    LONG(_dpsram_data_start);
    LONG(_dpsram_data_end);
    LONG(_dpsram_data_start_flash);
#ifdef AON_MAILBOX_BASE
    LONG(__aon_mbx_data_start__);
    LONG(__aon_mbx_data_end__);
    LONG(LOADADDR(.aon_mbx_data));
#endif
    LONG(0);
    LONG(0);
    LONG(0);
    _memmap_seg_srom0_end = ALIGN(0x8);
    . = ALIGN (8);
  } >srom0_seg :srom0_phdr

  .flash_text :
  {
    _flash_text_start = ABSOLUTE(.);
    *(.flash_text*)
    . = ALIGN(4);
    _flash_text_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr

  .flash_rodata : ALIGN(4)
  {
    _flash_rodata_start = ABSOLUTE(.);
    *(.flash_rodata*)
    . = ALIGN(4);
    _flash_rodata_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr

  .eshell_cmd : ALIGN(4)
  {
		__eshell_command_table_start = ABSOLUTE(.);
		KEEP(*(.eshell_command_table))
		__eshell_command_table_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr

  _vector_text_start_flash = (LOADADDR(.eshell_cmd) + SIZEOF(.eshell_cmd) + EXCEPTION_VECTOR_ALIGN_SIZE - 1);
  _vector_text_start_flash &= (0xFFFFFFFF - EXCEPTION_VECTOR_ALIGN_SIZE + 1);
  _vector_text_start = (HIFI4_ITCM_SIZE > 0) ? HIFI4_ITCM_BASE : _vector_text_start_flash;
  .Vector.text (_vector_text_start): AT(_vector_text_start_flash)
  {
    /* ################## exception and interrupt entry text ################### */
    _exce_vector_start = ABSOLUTE(.);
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
  } >vector_test_seg :iram0_0_phdr

  _ipsram_text_start_flash = LOADADDR(.Vector.text) + ((SIZEOF(.Vector.text) + 3) & 0xFFFFFFFC);
  .ipsram.text (_ipsram_text_start_flash) :
  {
    . = ALIGN (4);
    _memmap_mem_ipsram_start = ABSOLUTE(.);
    _ipsram_text_start = ABSOLUTE(.);
    . = ALIGN (16); /* reset_vecort need to align 16 */
    _reset_vector_text_start = ABSOLUTE(.);
    KEEP (*(.ResetVector.text))
    *(.ResetHandler.literal .ResetHandler.text)
    . = ALIGN (4);
    _reset_vector_text_end = ABSOLUTE(.);

    *(.psram_text* .psram_rodata* )
    *services/built-in.a:(.text.* .literal.*)
    *multimedia/built-in.a:(.text.* .literal.*)
    *platform/hifi/built-in.a:(.text.* .literal.*)
    *platform/drivers/built-in.a:(.text.* .literal.*)
    *platform/main/built-in.a:*(.text* .literal*)
    *platform/hal*:*(EXCLUDE_FILE (*hal_timer.o *hal_dma.o) .text.* .literal.*)
    *test/built-in.a:*(.text* .literal*)
    *utils*:*(.text.* .literal.*)

    /* print function */
    *:lib_a-vfprintf.o(.text* .literal*)
    *:lib_a-svfprintf.o(.text* .literal*)
    *:lib_a-vfiprintf.o(.text* .literal*)

    /* mangle and unwind function */
    *:cp-demangle.o(.text* .literal*)
    *:unwind-dw2-xtensa.o(.text* .literal*)
    *:unwind-dw2-fde.o(.text* .literal*)
    *:eh_personality.o(.text* .literal*)

    /* lib load */
    *libloader.a:*(.text* .literal*)

    /* system I/O interface */
    *libgloss.a:*(.text* .literal*)
    *:lib_a-fvwrite.o(.text* .literal*)
    *:lib_a-fwrite.o(.text* .literal*)
    *:lib_a-fputs.o(.text* .literal*)
    *:lib_a-fputc.o(.text* .literal*)

    /* libc_time */
    *:lib_a-ctime.o(.text* .literal*)
    *:lib_a-lcltime.o(.text* .literal*)
    *:lib_a-lcltime_r.o(.text* .literal*)
    *:lib_a-asctime.o(.text* .literal*)
    *:lib_a-asctime_r.o(.text* .literal*)

    /* print function related to libc_time */
    *:lib_a-siprintf.o(.text* .literal*)
    *:lib_a-svfiprintf.o(.text* .literal*)

    . = ALIGN (4);
    _ipsram_text_end = ABSOLUTE(.);
    . = ALIGN (64);

  } >srom0_seg :ipsram_text_phdr

  _ipsram_rodata_start_flash = LOADADDR(.ipsram.text) + ((SIZEOF(.ipsram.text) + 3) & 0xFFFFFFFC);
  .ipsram.rodata (.) :
  {
    . = ALIGN (4);
    _ipsram_rodata_start = ABSOLUTE(.);
    *(.psram_text* .psram_rodata* )
    *services/built-in.a:(.rodata* )
    *multimedia/built-in.a:(.rodata* )
    *platform/hifi/built-in.a:(.rodata* )
    *platform/drivers/built-in.a:(.rodata* )
    *platform/hal*:*(EXCLUDE_FILE (*hal_timer.o *hal_dma.o) .rodata*)
    *platform/main/built-in.a:*(.rodata* )
    *test/built-in.a:*(.rodata* )
    *utils*:*(.rodata* )
    /* put string into ipsram*/
    *:*(.rodata.str* )

    . = ALIGN (16);
    _ipsram_rodata_end = ABSOLUTE(.);

    _memmap_mem_ipsram_end = ABSOLUTE(.);
  } >srom0_seg :ipsram_rodata_phdr

  _kernel_text_start_flash = LOADADDR(.ipsram.rodata) + ((SIZEOF(.ipsram.rodata) + 3) & 0xFFFFFFFC);

  .kernel.text : AT(_kernel_text_start_flash)
  {
    _kernel_text_start = ABSOLUTE(.);

    _clib_text_start = ABSOLUTE(.);
    *(.clib.literal .clib.text)
    *(.itcm_text*)
    . = ALIGN (4);
    _clib_text_end = ABSOLUTE(.);

    _rtos_text_start = ABSOLUTE(.);
    *(.rtos.literal .rtos.text)
    . = ALIGN (4);
    _rtos_text_end = ABSOLUTE(.);

    _text_start = ABSOLUTE(.);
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
    _text_end = ABSOLUTE(.);

    _kernel_text_end = ABSOLUTE(.);
  } >kernel_test_seg :iram0_19_phdr

  _memmap_mem_iram0_max = ABSOLUTE(.);

#if (HIFI4_ITCM_SIZE > 0)
  __used_iram = _memmap_mem_iram0_max - _memmap_mem_iram0_start;
  __free_iram = _memmap_mem_iram0_end - _memmap_mem_iram0_max;
#else
  _memmap_mem_iram0_max = _memmap_mem_iram0_start;
  __used_iram = 0;
  __free_iram = 0;
#endif

  _dpsram_data_start_flash = (LOADADDR(.kernel.text) + SIZEOF(.kernel.text) + 3) & 0xFFFFFFFC;
#ifdef HIFI4_SYSRAM_COMPACT_LAYOUT
  _dpsram_data_start = _dpsram_data_start_flash;
#else
  _dpsram_data_start = (LOADADDR(.code_start_addr) + SIZEOF(.code_start_addr) + 3) & 0xFFFFFFFC;
#endif
  .dpsram.data (_dpsram_data_start): AT(_dpsram_data_start_flash)
  {
    . = ALIGN (4);
    _memmap_mem_dpsram_start = ABSOLUTE(.);
    *(.psram_data*)
#ifdef HIFI4_SYSRAM_COMPACT_LAYOUT
    *libc.a:*(.data*)
    *apps/voice_assist/built-in.a:*(.data*)
#endif
    *services/built-in.a:(.data*)
    *multimedia/built-in.a:(.data*)
    *platform/hifi/built-in.a:(.data*)
    *platform/drivers/built-in.a(.data*)
    *platform/main/built-in.a:*(.data* )
    *test/built-in.a:*(.data* )
    *utils*:*(.data* )

    . = ALIGN (4);
    _dpsram_data_end = ABSOLUTE(.);
  } >psram_seg :dpsram_data_phdr

#ifdef HIFI4_SYSRAM_COMPACT_LAYOUT
  _dpsram_bss_start_vma = (LOADADDR(.code_start_addr) + SIZEOF(.code_start_addr) + 3) & 0xFFFFFFFC;
#else
  _dpsram_bss_start_vma = _dpsram_data_end;
#endif
  .dpsram.bss (_dpsram_bss_start_vma) (NOLOAD) :
  {
    . = ALIGN (4);
    _dpsram_bss_start = ABSOLUTE(.);
    *(.psram_bss*)
    *rtos/built-in.a:(.bss.ucHeap)
    *services/built-in.a:(EXCLUDE_FILE(*app_rpc_loop.o *anc_assist_dsp.o *anc_assist_vpu_wsd_standalone.o *mcx_utils.o *rpc_bth_dsp.o *anc_assist_heap.o) .bss*)
    *multimedia/built-in.a:(.bss*)
    *platform/hifi/built-in.a:(.bss*)
    *platform/drivers/built-in.a(.bss*)
    *platform/main/built-in.a:*(.bss* )
    *test/built-in.a:*(.bss* )
    *utils*:*(.bss* )
    . = ALIGN (4);
    _dpsram_bss_end = ABSOLUTE(.);
  } >psram_seg :dpsram_bss_phdr

  _dpsram_region_end = ABSOLUTE((HIFI4_PSRAM_BASE + HIFI4_PSRAM_SIZE) & 0xFFFFFFF8);
  .dpsram.others (_dpsram_bss_end) (NOLOAD) :
  {
    . = ALIGN(8);
    _dpsram_heap_start = ABSOLUTE(.);
    /* Keep the counter monotonic: when the layout exceeds the window the link
       must fail as a psram_seg region overflow (which still emits the map and
       the exact overflow size), not as "cannot move location counter backwards". */
    . = ABSOLUTE(MAX(_dpsram_heap_start, _dpsram_region_end));
    _dpsram_heap_end = ABSOLUTE(.);

    _memmap_mem_dpsram_end = ABSOLUTE(.);
    ASSERT(_dpsram_heap_start <= _dpsram_region_end, "Insufficient sysram: image + bss exceed the HIFI4_PSRAM window");
    ASSERT(_memmap_mem_ipsram_start <= _memmap_mem_dpsram_end, "Insufficient psram space");
  } >psram_seg :dpsram_other_phdr

  _clib_rodata_vma = (LOADADDR(.dpsram.data) + SIZEOF(.dpsram.data) + 15) & 0xFFFFFFF0;
  .clib.rodata (_clib_rodata_vma) : AT(_clib_rodata_vma)
  {
    _clib_rodata_start = ABSOLUTE(.);
    *(.clib.rodata)
    . = ALIGN (4);
    _clib_rodata_end = ABSOLUTE(.);
  } >psram_seg :dsram_rodata_phdr

  _rtos_rodata_vma = (ADDR(.clib.rodata) + SIZEOF(.clib.rodata) + 15) & 0xFFFFFFF0;
  .rtos.rodata (_rtos_rodata_vma) : AT(_rtos_rodata_vma)
  {
    _rtos_rodata_start = ABSOLUTE(.);
    *(.rtos.rodata)
    . = ALIGN (4);
    _rtos_rodata_end = ABSOLUTE(.);
  } >psram_seg :dsram_rodata_phdr

  _rodata_vma = (ADDR(.rtos.rodata) + SIZEOF(.rtos.rodata) + 15) & 0xFFFFFFF0;
  .rodata (_rodata_vma) : AT(_rodata_vma)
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
    LONG(_dpsram_bss_start)
    LONG(_dpsram_bss_end)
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
  } >psram_seg :dsram_rodata_phdr

  .clib.data : AT((LOADADDR(.rodata) + SIZEOF(.rodata) + 3) & 0xFFFFFFFC) ALIGN(4)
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

  .dtcm.bss (NOLOAD) : ALIGN(8)
  {
    . = ALIGN (8);
    _dtcm_bss_start = ABSOLUTE(.);
    *(.dtcm.bss.*)
    *services/built-in.a:*anc_assist_vpu_wsd_standalone.o(.bss*)
    *services/built-in.a:*app_rpc_loop.o(.bss*)
    *services/built-in.a:*anc_assist_dsp.o(.bss*)
    *services/built-in.a:*anc_assist_heap.o(.bss*)
    *services/built-in.a:*mcx_utils.o(.bss*)
    *services/built-in.a:*rpc_bth_dsp.o(.bss*)
    . = ALIGN (8);
    _dtcm_bss_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_bss_phdr


  .bss (NOLOAD) : ALIGN(8)
  {
    . = ALIGN (8);
    _bss_start = ABSOLUTE(.);
    _sbss = ABSOLUTE(_bss_start);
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
    _ebss = ABSOLUTE(_bss_end);
    _memmap_seg_sram0_end = ALIGN(0x8);
  } >dram0_0_seg :dram0_0_bss_phdr

  .data : AT((LOADADDR(.rtos.data) + SIZEOF(.rtos.data) + 3) & 0xFFFFFFFC) ALIGN(4)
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
#ifndef AON_MAILBOX_BASE
#ifdef OPENAMP_ENABLE
    . = ALIGN (8);
    __resource_table_start__ = .;
    KEEP(*(.resource_table*))
    __resource_table_end__ = .;
#endif
#endif
    _data_end = ABSOLUTE(.);
    _end = ALIGN(0x8);
    PROVIDE(end = ALIGN(0x8));
    _memmap_mem_dram0_0_max = ALIGN(0x8);
    ASSERT(_memmap_mem_dram0_0_max <= (ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg) - STACK_SECTION_SIZE), "Insufficient DTCM space for stack");
  } >dram0_0_seg :dram0_1_phdr

  __used_dram =  _memmap_mem_dram0_0_max - ORIGIN(dram0_0_seg) + STACK_SECTION_SIZE;
  __free_dram = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg) - _memmap_mem_dram0_0_max - STACK_SECTION_SIZE;

  PROVIDE(__stack = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg));
  _stack_sentry = __stack - STACK_SECTION_SIZE;
  _heap_sentry = _stack_sentry - 0x8;
  _sheap = _memmap_mem_dram0_0_max;
  _eheap = _heap_sentry;
  ASSERT(_sheap <= _eheap, "Insufficient DTCM space for heap sentry")
  g_idlestack = _stack_sentry;

  __aon_mbx_data_start_load__ = (LOADADDR(.data) + SIZEOF(.data));

#ifdef AON_MAILBOX_BASE
  .aon_mbx_data : AT (__aon_mbx_data_start_load__)
  {
    __aon_mbx_data_start__ = .;
    *(.aon_mbx_data*)
    . = ALIGN(4);
#ifdef OPENAMP_ENABLE
    . = ALIGN (8);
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

  __boot_struct_build_info = __aon_mbx_data_end_load__;
  .build_info (__boot_struct_build_info): AT(__boot_struct_build_info)
  {
    KEEP(*(.build_info))
    . = ALIGN(4);
  } > srom0_seg :srom0_phdr

  /* The following section MUST be the last loaded section */
  .code_start_addr (.) :
  {
    LONG(0);
    LONG(0xBE57341D);
    LONG(ABSOLUTE(ORIGIN(srom0_seg)));
    _memmap_mem_srom_max = ABSOLUTE(.);
    ASSERT(_memmap_mem_srom_max <= _memmap_mem_srom_end, "Insufficient ROM space");
  } > srom0_seg

  __used_srom =  _memmap_mem_srom_max - _memmap_mem_srom_start;
  __free_srom = _memmap_mem_srom_end - _memmap_mem_srom_max;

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

