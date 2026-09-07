/* This linker script generated from xt-genldscripts.tpp for LSP D:/WorkSpace/BesDsp/04-09/Xplorer4/test3/RI-2020.5/hifi4_bes_fpga/test3 */
/* Linker Script for default link */
MEMORY
{
  iram0_0_seg :                       	org = 0x00800000, len = 0x2E0
  iram0_1_seg :                       	org = 0x008002E0, len = 0x1FD20
  sram1_seg :                         	org = 0x20220400, len = 0x178
  sram2_seg :                         	org = 0x20220578, len = 0x8
  sram3_seg :                         	org = 0x20220580, len = 0x38
  sram4_seg :                         	org = 0x202205B8, len = 0x8
  sram5_seg :                         	org = 0x202205C0, len = 0x38
  sram6_seg :                         	org = 0x202205F8, len = 0x8
  sram7_seg :                         	org = 0x20220600, len = 0x38
  sram8_seg :                         	org = 0x20220638, len = 0x8
  sram9_seg :                         	org = 0x20220640, len = 0x38
  sram10_seg :                        	org = 0x20220678, len = 0x48
  sram11_seg :                        	org = 0x202206C0, len = 0x38
  sram12_seg :                        	org = 0x202206F8, len = 0x8
  sram13_seg :                        	org = 0x20220700, len = 0x38
  sram14_seg :                        	org = 0x20220738, len = 0x8
  sram15_seg :                        	org = 0x20220740, len = 0x38
  sram16_seg :                        	org = 0x20220778, len = 0x8
  sram17_seg :                        	org = 0x20220780, len = 0x40
  sram18_seg :                        	org = 0x202207C0, len = 0x19F840
  dram0_0_seg :                       	org = 0x20800000, len = 0x40000 - 0x10
  srom0_seg :                         	org = 0x34050000, len = 0x40000
}

PHDRS
{
  iram0_0_phdr PT_LOAD;
  iram0_1_phdr PT_LOAD;
  sram0_phdr PT_LOAD;
  sram1_phdr PT_LOAD;
  sram2_phdr PT_LOAD;
  sram3_phdr PT_LOAD;
  sram4_phdr PT_LOAD;
  sram5_phdr PT_LOAD;
  sram6_phdr PT_LOAD;
  sram7_phdr PT_LOAD;
  sram8_phdr PT_LOAD;
  sram9_phdr PT_LOAD;
  sram10_phdr PT_LOAD;
  sram11_phdr PT_LOAD;
  sram12_phdr PT_LOAD;
  sram13_phdr PT_LOAD;
  sram14_phdr PT_LOAD;
  sram15_phdr PT_LOAD;
  sram16_phdr PT_LOAD;
  sram17_phdr PT_LOAD;
  sram18_phdr PT_LOAD;
  sram18_bss_phdr PT_LOAD;
  dram0_0_phdr PT_LOAD;
  dram0_0_bss_phdr PT_LOAD;
  srom0_phdr PT_LOAD;
}


/*  Default entry point:  */
ENTRY(_ResetVector)


/*  Memory boundary addresses:  */
_memmap_mem_iram0_start = 0x800000;
_memmap_mem_iram0_end   = 0x820000;
_memmap_mem_sram_start = 0x20220000;
_memmap_mem_sram_end   = 0x203c0000;
_memmap_mem_dram0_start = 0x20800000;
_memmap_mem_dram0_end   = 0x20840000;
_memmap_mem_srom_start = 0x34050000;
_memmap_mem_srom_end   = 0x34090000;

/*  Memory segment boundary addresses:  */
_memmap_seg_iram0_0_start = 0x800000;
_memmap_seg_iram0_0_max   = 0x8002e0;
_memmap_seg_iram0_1_start = 0x8002e0;
_memmap_seg_iram0_1_max   = 0x820000;
_memmap_seg_sram1_start = 0x20220400;
_memmap_seg_sram1_max   = 0x20220578;
_memmap_seg_sram2_start = 0x20220578;
_memmap_seg_sram2_max   = 0x20220580;
_memmap_seg_sram3_start = 0x20220580;
_memmap_seg_sram3_max   = 0x202205b8;
_memmap_seg_sram4_start = 0x202205b8;
_memmap_seg_sram4_max   = 0x202205c0;
_memmap_seg_sram5_start = 0x202205c0;
_memmap_seg_sram5_max   = 0x202205f8;
_memmap_seg_sram6_start = 0x202205f8;
_memmap_seg_sram6_max   = 0x20220600;
_memmap_seg_sram7_start = 0x20220600;
_memmap_seg_sram7_max   = 0x20220638;
_memmap_seg_sram8_start = 0x20220638;
_memmap_seg_sram8_max   = 0x20220640;
_memmap_seg_sram9_start = 0x20220640;
_memmap_seg_sram9_max   = 0x20220678;
_memmap_seg_sram10_start = 0x20220678;
_memmap_seg_sram10_max   = 0x202206c0;
_memmap_seg_sram11_start = 0x202206c0;
_memmap_seg_sram11_max   = 0x202206f8;
_memmap_seg_sram12_start = 0x202206f8;
_memmap_seg_sram12_max   = 0x20220700;
_memmap_seg_sram13_start = 0x20220700;
_memmap_seg_sram13_max   = 0x20220738;
_memmap_seg_sram14_start = 0x20220738;
_memmap_seg_sram14_max   = 0x20220740;
_memmap_seg_sram15_start = 0x20220740;
_memmap_seg_sram15_max   = 0x20220778;
_memmap_seg_sram16_start = 0x20220778;
_memmap_seg_sram16_max   = 0x20220780;
_memmap_seg_sram17_start = 0x20220780;
_memmap_seg_sram17_max   = 0x202207c0;
_memmap_seg_sram18_start = 0x202207c0;
_memmap_seg_sram18_max   = 0x203c0000;
_memmap_seg_dram0_0_start = 0x20800000;
_memmap_seg_dram0_0_max   = 0x20840000;
_memmap_seg_srom0_start = 0x34050000;
_memmap_seg_srom0_max   = 0x34090000;

PROVIDE(_memmap_reset_vector = 0x34050000+0x10);
PROVIDE(_memmap_vecbase_reset = 0x20220400);
/* Various memory-map dependent cache attribute settings: */
_memmap_cacheattr_wb_base = 0x00000014;
_memmap_cacheattr_wt_base = 0x00000034;
_memmap_cacheattr_bp_base = 0x00000044;
_memmap_cacheattr_unused_mask = 0xFFFFFF00;
_memmap_cacheattr_wb_trapnull = 0x44444414;
_memmap_cacheattr_wba_trapnull = 0x44444414;
_memmap_cacheattr_wbna_trapnull = 0x44444424;
_memmap_cacheattr_wt_trapnull = 0x44444434;
_memmap_cacheattr_bp_trapnull = 0x44444444;
_memmap_cacheattr_wb_strict = 0x00000014;
_memmap_cacheattr_wt_strict = 0x00000034;
_memmap_cacheattr_bp_strict = 0x00000044;
_memmap_cacheattr_wb_allvalid = 0x44444414;
_memmap_cacheattr_wt_allvalid = 0x44444434;
_memmap_cacheattr_bp_allvalid = 0x44444444;
_memmap_region_map = 0x00000003;
PROVIDE(_memmap_cacheattr_reset = _memmap_cacheattr_wb_trapnull);

SECTIONS
{
  .boot_struct (ORIGIN(srom0_seg)) : ALIGN(4)
  {
    KEEP(*(.boot_struct))
    . = ALIGN(4);
  } > srom0_seg :srom0_phdr

  .ResetVector.text : ALIGN(4)
  {
    KEEP (*(.ResetVector.text))
    . = ALIGN (4);
  } >srom0_seg :srom0_phdr

  .ResetHandler.text : ALIGN(4)
  {
    *(.ResetHandler.literal .ResetHandler.text)
    . = ALIGN (4);
    _ResetHandler_text_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr
  
  .srom.rodata : ALIGN(4)
  {
    _srom_rodata_start = ABSOLUTE(.);
    *(.srom.rodata)
    . = ALIGN (4);
    _srom_rodata_end = ABSOLUTE(.);
  } >srom0_seg :srom0_phdr

  .srom.text : ALIGN(4)
  {
    _srom_text_start = ABSOLUTE(.);
    *(.srom.literal .srom.text)
    . = ALIGN(4);
    _rom_store_table = .;
    LONG(_iram0_text_start);
    LONG(_iram0_text_end);
    LONG(LOADADDR(.iram0.text));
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
    LONG(_sram_rodata_start);
    LONG(_sram_rodata_end);
    LONG(LOADADDR(.sram.rodata));
    LONG(_clib_rodata_start);
    LONG(_clib_rodata_end);
    LONG(LOADADDR(.clib.rodata));
    LONG(_rtos_rodata_start);
    LONG(_rtos_rodata_end);
    LONG(LOADADDR(.rtos.rodata));
    LONG(_rodata_start);
    LONG(_rodata_end);
    LONG(LOADADDR(.rodata));
    LONG(_sram_text_start);
    LONG(_sram_text_end);
    LONG(LOADADDR(.sram.text));
    LONG(_text_start);
    LONG(_text_end);
    LONG(LOADADDR(.text));
    LONG(_clib_text_start);
    LONG(_clib_text_end);
    LONG(LOADADDR(.clib.text));
    LONG(_rtos_text_start);
    LONG(_rtos_text_end);
    LONG(LOADADDR(.rtos.text));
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
    LONG(_sram_data_start);
    LONG(_sram_data_end);
    LONG(LOADADDR(.sram.data));
    LONG(_data_start);
    LONG(_data_end);
    LONG(LOADADDR(.data));
    LONG(__llvm_prf_names_start);
    LONG(__llvm_prf_names_end);
    LONG(LOADADDR(__llvm_prf_names));
    LONG(_dram0_rodata_start);
    LONG(_dram0_rodata_end);
    LONG(LOADADDR(.dram0.rodata));
    LONG(_dram0_data_start);
    LONG(_dram0_data_end);
    LONG(LOADADDR(.dram0.data));
    LONG(0);
    LONG(0);
    LONG(0);
    _rom_store = .;
    . = ALIGN (4);
    _srom_text_end = ABSOLUTE(.);
    _memmap_seg_srom0_end = ALIGN(0x8);
  } >srom0_seg :srom0_phdr

  .iram0.text : AT(LOADADDR(.srom.text) + ((SIZEOF(.srom.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _iram0_text_start = ABSOLUTE(.);
    *(.iram0.literal .iram.literal .iram.text.literal .iram0.text .iram.text)
    . = ALIGN (4);
    _iram0_text_end = ABSOLUTE(.);
    _memmap_seg_iram0_1_end = ALIGN(0x8);
  } >iram0_1_seg :iram0_1_phdr

  _memmap_mem_iram0_max = ABSOLUTE(.);


  .WindowVectors.text : AT(LOADADDR(.iram0.text) + ((SIZEOF(.iram0.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _WindowVectors_text_start = ABSOLUTE(.);
    KEEP (*(.WindowVectors.text))
    . = ALIGN (4);
    _WindowVectors_text_end = ABSOLUTE(.);
    _memmap_seg_sram1_end = ALIGN(0x8);
  } >sram1_seg :sram1_phdr


  .Level2InterruptVector.literal : AT(LOADADDR(.WindowVectors.text) + ((SIZEOF(.WindowVectors.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level2InterruptVector_literal_start = ABSOLUTE(.);
    *(.Level2InterruptVector.literal)
    . = ALIGN (4);
    _Level2InterruptVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram2_end = ALIGN(0x8);
  } >sram2_seg :sram2_phdr


  .Level2InterruptVector.text : AT(LOADADDR(.Level2InterruptVector.literal) + ((SIZEOF(.Level2InterruptVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level2InterruptVector_text_start = ABSOLUTE(.);
    KEEP (*(.Level2InterruptVector.text))
    . = ALIGN (4);
    _Level2InterruptVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram3_end = ALIGN(0x8);
  } >sram3_seg :sram3_phdr


  .Level3InterruptVector.literal : AT(LOADADDR(.Level2InterruptVector.text) + ((SIZEOF(.Level2InterruptVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level3InterruptVector_literal_start = ABSOLUTE(.);
    *(.Level3InterruptVector.literal)
    . = ALIGN (4);
    _Level3InterruptVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram4_end = ALIGN(0x8);
  } >sram4_seg :sram4_phdr


  .Level3InterruptVector.text : AT(LOADADDR(.Level3InterruptVector.literal) + ((SIZEOF(.Level3InterruptVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level3InterruptVector_text_start = ABSOLUTE(.);
    KEEP (*(.Level3InterruptVector.text))
    . = ALIGN (4);
    _Level3InterruptVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram5_end = ALIGN(0x8);
  } >sram5_seg :sram5_phdr


  .Level4InterruptVector.literal : AT(LOADADDR(.Level3InterruptVector.text) + ((SIZEOF(.Level3InterruptVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level4InterruptVector_literal_start = ABSOLUTE(.);
    *(.Level4InterruptVector.literal)
    . = ALIGN (4);
    _Level4InterruptVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram6_end = ALIGN(0x8);
  } >sram6_seg :sram6_phdr


  .Level4InterruptVector.text : AT(LOADADDR(.Level4InterruptVector.literal) + ((SIZEOF(.Level4InterruptVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _Level4InterruptVector_text_start = ABSOLUTE(.);
    KEEP (*(.Level4InterruptVector.text))
    . = ALIGN (4);
    _Level4InterruptVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram7_end = ALIGN(0x8);
  } >sram7_seg :sram7_phdr


  .DebugExceptionVector.literal : AT(LOADADDR(.Level4InterruptVector.text) + ((SIZEOF(.Level4InterruptVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DebugExceptionVector_literal_start = ABSOLUTE(.);
    *(.DebugExceptionVector.literal)
    . = ALIGN (4);
    _DebugExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram8_end = ALIGN(0x8);
  } >sram8_seg :sram8_phdr


  .DebugExceptionVector.text : AT(LOADADDR(.DebugExceptionVector.literal) + ((SIZEOF(.DebugExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DebugExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.DebugExceptionVector.text))
    . = ALIGN (4);
    _DebugExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram9_end = ALIGN(0x8);
  } >sram9_seg :sram9_phdr


  .NMIExceptionVector.literal : AT(LOADADDR(.DebugExceptionVector.text) + ((SIZEOF(.DebugExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _NMIExceptionVector_literal_start = ABSOLUTE(.);
    *(.NMIExceptionVector.literal)
    . = ALIGN (4);
    _NMIExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram10_end = ALIGN(0x8);
  } >sram10_seg :sram10_phdr


  .NMIExceptionVector.text : AT(LOADADDR(.NMIExceptionVector.literal) + ((SIZEOF(.NMIExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _NMIExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.NMIExceptionVector.text))
    . = ALIGN (4);
    _NMIExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram11_end = ALIGN(0x8);
  } >sram11_seg :sram11_phdr


  .KernelExceptionVector.literal : AT(LOADADDR(.NMIExceptionVector.text) + ((SIZEOF(.NMIExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _KernelExceptionVector_literal_start = ABSOLUTE(.);
    *(.KernelExceptionVector.literal)
    . = ALIGN (4);
    _KernelExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram12_end = ALIGN(0x8);
  } >sram12_seg :sram12_phdr


  .KernelExceptionVector.text : AT(LOADADDR(.KernelExceptionVector.literal) + ((SIZEOF(.KernelExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _KernelExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.KernelExceptionVector.text))
    . = ALIGN (4);
    _KernelExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram13_end = ALIGN(0x8);
  } >sram13_seg :sram13_phdr


  .UserExceptionVector.literal : AT(LOADADDR(.KernelExceptionVector.text) + ((SIZEOF(.KernelExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _UserExceptionVector_literal_start = ABSOLUTE(.);
    *(.UserExceptionVector.literal)
    . = ALIGN (4);
    _UserExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram14_end = ALIGN(0x8);
  } >sram14_seg :sram14_phdr


  .UserExceptionVector.text : AT(LOADADDR(.UserExceptionVector.literal) + ((SIZEOF(.UserExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _UserExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.UserExceptionVector.text))
    . = ALIGN (4);
    _UserExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram15_end = ALIGN(0x8);
  } >sram15_seg :sram15_phdr


  .DoubleExceptionVector.literal : AT(LOADADDR(.UserExceptionVector.text) + ((SIZEOF(.UserExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DoubleExceptionVector_literal_start = ABSOLUTE(.);
    *(.DoubleExceptionVector.literal)
    . = ALIGN (4);
    _DoubleExceptionVector_literal_end = ABSOLUTE(.);
    _memmap_seg_sram16_end = ALIGN(0x8);
  } >sram16_seg :sram16_phdr


  .DoubleExceptionVector.text : AT(LOADADDR(.DoubleExceptionVector.literal) + ((SIZEOF(.DoubleExceptionVector.literal) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _DoubleExceptionVector_text_start = ABSOLUTE(.);
    KEEP (*(.DoubleExceptionVector.text))
    . = ALIGN (4);
    _DoubleExceptionVector_text_end = ABSOLUTE(.);
    _memmap_seg_sram17_end = ALIGN(0x8);
  } >sram17_seg :sram17_phdr


  .sram.rodata : AT(LOADADDR(.DoubleExceptionVector.text) + ((SIZEOF(.DoubleExceptionVector.text) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _sram_rodata_start = ABSOLUTE(.);
    *(.sram.rodata)
    . = ALIGN (4);
    _sram_rodata_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .clib.rodata : AT(LOADADDR(.sram.rodata) + (ADDR(.clib.rodata) - ADDR(.sram.rodata))) ALIGN(4)
  {
    _clib_rodata_start = ABSOLUTE(.);
    *(.clib.rodata)
    . = ALIGN (4);
    _clib_rodata_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .rtos.rodata : AT(LOADADDR(.clib.rodata) + (ADDR(.rtos.rodata) - ADDR(.clib.rodata))) ALIGN(4)
  {
    _rtos_rodata_start = ABSOLUTE(.);
    *(.rtos.rodata)
    . = ALIGN (4);
    _rtos_rodata_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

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
    LONG(_dram0_bss_start)
    LONG(_dram0_bss_end)
    _bss_table_end = ABSOLUTE(.);
    . = ALIGN (4);
    _rodata_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .sram.text : AT(LOADADDR(.rodata) + (ADDR(.sram.text) - ADDR(.rodata))) ALIGN(4)
  {
    _sram_text_start = ABSOLUTE(.);
    *(.sram.literal .sram.text)
    . = ALIGN (4);
    _sram_text_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .text : AT(LOADADDR(.sram.text) + (ADDR(.text) - ADDR(.sram.text))) ALIGN(4)
  {
    _stext = .;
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
    _etext = .;
  } >sram18_seg :sram18_phdr

  .clib.text : AT(LOADADDR(.text) + (ADDR(.clib.text) - ADDR(.text))) ALIGN(4)
  {
    _clib_text_start = ABSOLUTE(.);
    *(.clib.literal .clib.text)
    . = ALIGN (4);
    _clib_text_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .rtos.text : AT(LOADADDR(.clib.text) + (ADDR(.rtos.text) - ADDR(.clib.text))) ALIGN(4)
  {
    _rtos_text_start = ABSOLUTE(.);
    *(.rtos.literal .rtos.text)
    . = ALIGN (4);
    _rtos_text_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .clib.data : AT(LOADADDR(.rtos.text) + (ADDR(.clib.data) - ADDR(.rtos.text))) ALIGN(4)
  {
    _clib_data_start = ABSOLUTE(.);
    *(.clib.data)
    . = ALIGN (4);
    _clib_data_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .clib.percpu.data : AT(LOADADDR(.clib.data) + (ADDR(.clib.percpu.data) - ADDR(.clib.data))) ALIGN(4)
  {
    _clib_percpu_data_start = ABSOLUTE(.);
    *(.clib.percpu.data)
    . = ALIGN (4);
    _clib_percpu_data_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .rtos.percpu.data : AT(LOADADDR(.clib.percpu.data) + (ADDR(.rtos.percpu.data) - ADDR(.clib.percpu.data))) ALIGN(4)
  {
    _rtos_percpu_data_start = ABSOLUTE(.);
    *(.rtos.percpu.data)
    . = ALIGN (4);
    _rtos_percpu_data_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .rtos.data : AT(LOADADDR(.rtos.percpu.data) + (ADDR(.rtos.data) - ADDR(.rtos.percpu.data))) ALIGN(4)
  {
    _rtos_data_start = ABSOLUTE(.);
    *(.rtos.data)
    . = ALIGN (4);
    _rtos_data_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .sram.data : AT(LOADADDR(.rtos.data) + (ADDR(.sram.data) - ADDR(.rtos.data))) ALIGN(4)
  {
    _sram_data_start = ABSOLUTE(.);
    *(.sram.data)
    . = ALIGN (4);
    _sram_data_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .data : AT(LOADADDR(.sram.data) + (ADDR(.data) - ADDR(.sram.data))) ALIGN(4)
  {
    _data_start = ABSOLUTE(.);
    *(.data)
    *(SORT(.data.sort.*))
    KEEP (*(SORT(.data.keepsort.*) .data.keep.*))
    *(.data.*)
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
    _data_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  __llvm_prf_names : AT(LOADADDR(.data) + (ADDR(__llvm_prf_names) - ADDR(.data))) ALIGN(4)
  {
    __llvm_prf_names_start = ABSOLUTE(.);
    *(__llvm_prf_names)
    . = ALIGN (4);
    __llvm_prf_names_end = ABSOLUTE(.);
  } >sram18_seg :sram18_phdr

  .bss (NOLOAD) : ALIGN(8)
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
    *(.sram.bss)
    . = ALIGN (8);
    _bss_end = ABSOLUTE(.);
    _end = ALIGN(0x8);
    PROVIDE(end = ALIGN(0x8));
    _stack_sentry = ALIGN(0x8);
    _memmap_seg_sram18_end = ALIGN(0x8);
  } >sram18_seg :sram18_bss_phdr

  PROVIDE(__stack = 0x203a0000);
  _heap_sentry = 0x203a0000;
  _memmap_mem_sram_max = ABSOLUTE(.);

  .dram0.rodata : AT(LOADADDR(__llvm_prf_names) + ((SIZEOF(__llvm_prf_names) + 3) & 0xFFFFFFFC)) ALIGN(4)
  {
    _dram0_rodata_start = ABSOLUTE(.);
    *(.dram0.rodata)
    *(.dram.rodata)
    . = ALIGN (4);
    _dram0_rodata_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .dram0.data : AT(LOADADDR(.dram0.rodata) + (ADDR(.dram0.data) - ADDR(.dram0.rodata))) ALIGN(4)
  {
    _dram0_data_start = ABSOLUTE(.);
    *(.dram0.data)
    *(.dram.data)
    *(.dtcm.data.*)
    . = ALIGN (4);
    _dram0_data_end = ABSOLUTE(.);
  } >dram0_0_seg :dram0_0_phdr

  .dram0.bss (NOLOAD) : ALIGN(8)
  {
    . = ALIGN (8);
    _dram0_bss_start = ABSOLUTE(.);
    *(.dram0.bss)
    *(.dtcm.bss.*)
    . = ALIGN (8);
    _dram0_bss_end = ABSOLUTE(.);
    _memmap_seg_dram0_0_end = ALIGN(0x8);
  } >dram0_0_seg :dram0_0_bss_phdr

  _memmap_mem_dram0_max = ABSOLUTE(.);

  .flash_text LOADADDR(.dram0.data) + SIZEOF(.dram0.data) :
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

  .build_info (.) :
  {
    __build_info_start = .;
    KEEP(*(.build_info))
    . = ALIGN(4);
  } > srom0_seg :srom0_phdr =0x00000000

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
  .debug.xt.callgraph 0 :
  {
    KEEP (*(.debug.xt.callgraph .debug.xt.callgraph.* .gnu.linkonce.xt.callgraph.*))
  }
}

