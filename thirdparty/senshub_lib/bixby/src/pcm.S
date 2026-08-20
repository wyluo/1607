
#define TO_STRING_A(s)                  # s
#define TO_STRING(s)                    TO_STRING_A(s)

.globl __ss_pcm_start
.globl __ss_pcm_end
.globl __ss_model_start
.globl __ss_model_end

.section .rodata
.balign 4

__ss_pcm_start:
/*
	 .incbin TO_STRING(babble_background_10s.pcm)
     */
__ss_pcm_end:

.balign 4

__ss_model_start:
/*	.incbin TO_STRING(hibixby_dsp_ko_kr_merge.bin) */
	.incbin TO_STRING(buds_dsp_inv_hibixby.bin)
	. = __ss_model_start + 0x8000
__ss_model_end:

.end

