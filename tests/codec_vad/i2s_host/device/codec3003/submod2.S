	.globl __bes_code_start
	.globl __bes_code_end
	.section .data
	.balign 4
__bes_code_start:
	.incbin "CRC_codec_device.bin"
__bes_code_end:
