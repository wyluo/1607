#ifdef VOICEWAKE_ALGO_ID_A5
	.globl __hw_start
	.globl __hw_end
	.section .flash_rodata
__hw_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/sensory_algo/sysConfig.bin"
__hw_end:

	.globl __vs_start
	.globl __vs_end
	.section .flash_rodata
__vs_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/sensory_algo/boskoApp.bin"
__vs_end:

#ifdef IDLE_ALEXA_KWD
	.globl __alexa_am_start
	.globl __alexa_am_end
	.section .flash_rodata
__alexa_am_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/sensory_algo/alexa_am.bin"
__alexa_am_end:

	.globl __alexa_search_start
	.globl __alexa_search_end
	.section .flash_rodata
__alexa_search_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/sensory_algo/alexa_search.bin"
__alexa_search_end:
#endif

#ifdef CALL_ANSWER_IGNORE_KWD
	.globl __answer_ignore_am_start
	.globl __answer_ignore_am_end
	.section .flash_rodata
__answer_ignore_am_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/sensory_algo/answer_ignore_am.bin"
__answer_ignore_am_end:

	.globl __answer_ignore_search_start
	.globl __answer_ignore_search_end
	.section .flash_rodata
__answer_ignore_search_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/sensory_algo/answer_ignore_search.bin"
__answer_ignore_search_end:
#endif

#elif defined (VOICEWAKE_ALGO_ID_AE)
	.globl __hw_start
	.globl __hw_end
	.section .flash_rodata
__hw_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/retune_algo/sysConfig.bin"
__hw_end:

	.globl __vs_start
	.globl __vs_end
	.section .flash_rodata
__vs_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/retune_algo/boskoApp.bin"
__vs_end:

#ifdef IDLE_ALEXA_KWD
	.globl __alexa_start
	.globl __alexa_end
	.section .flash_rodata
__alexa_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/retune_algo/alexa.bin"
__alexa_end:
#endif

#ifdef CALL_ANSWER_IGNORE_KWD
	.globl __answer_ignore_start
	.globl __answer_ignore_end
	.section .flash_rodata
__answer_ignore_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/retune_algo/answer_ignore.bin"
__answer_ignore_end:
#endif

#else //knowles algo
	.globl __hw_start
	.globl __hw_end
	.section .flash_rodata
__hw_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/knowles_algo/sysConfig.bin"
__hw_end:

	.globl __vs_start
	.globl __vs_end
	.section .flash_rodata
__vs_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/knowles_algo/boskoApp.bin"
__vs_end:

#ifdef IDLE_ALEXA_KWD
	.globl __alexa_start
	.globl __alexa_end
	.section .flash_rodata
__alexa_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/knowles_algo/alexa.bin"
__alexa_end:
#endif

#ifdef CALL_ANSWER_IGNORE_KWD
	.globl __answer_start
	.globl __answer_end
	.section .flash_rodata
__answer_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/knowles_algo/answer.bin"
__answer_end:

	.globl __ignore_start
	.globl __ignore_end
	.section .flash_rodata
__ignore_start:
    .incbin "../../../thirdparty/knowles_uart_lib/knowles_firmware/knowles_algo/ignore.bin"
__ignore_end:
#endif
#endif
