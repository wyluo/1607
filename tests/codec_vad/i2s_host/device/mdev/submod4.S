	.globl __bes_code_app_start
	.globl __bes_code_app_end
	.section .data
	.balign 4
__bes_code_app_start:
	.incbin "mem_test_app.bin"
__bes_code_app_end:
