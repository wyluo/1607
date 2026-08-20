	.globl __g_cybase_start
	.globl __g_cygroup_start
	.globl __g_cybase_start2
	.globl __g_cygroup_start2	
	//placing cyberon module data in sram will reduce some CPU usage(about 10%)
#ifdef KWS_IN_RAM
	.section .data
#else
	.section .flash_rodata
#endif
	.balign 4
__g_cybase_start:
	.incbin "CYBase_1.mod"
__g_cygroup_start:
	.incbin "Group_1.mod"
__g_cybase_start2:
	.incbin "CYBase_2.mod"
__g_cygroup_start2:
	.incbin "Group_2.mod"
