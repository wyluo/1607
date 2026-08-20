	.globl __bes_code_boot_start
	.globl __bes_code_boot_end
	.section .data
	.balign 4
__bes_code_boot_start:
	.incbin "mem_test_boot.bin"
__bes_code_boot_end:
