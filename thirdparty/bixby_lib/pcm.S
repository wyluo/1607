
#define TO_STRING_A(s)                  # s
#define TO_STRING(s)                    TO_STRING_A(s)

.globl __ss_pcm_start
.globl __ss_pcm_end
.globl embedded_bixby_model_file_default_start
.globl embedded_bixby_model_file_default_end
.globl embedded_bixby_model_file_de_de_start
.globl embedded_bixby_model_file_de_de_end
.globl embedded_bixby_model_file_en_gb_start
.globl embedded_bixby_model_file_en_gb_end
.globl embedded_bixby_model_file_en_us_start
.globl embedded_bixby_model_file_en_us_end
.globl embedded_bixby_model_file_es_es_start
.globl embedded_bixby_model_file_es_es_end
.globl embedded_bixby_model_file_fr_fr_start
.globl embedded_bixby_model_file_fr_fr_end
.globl embedded_bixby_model_file_it_it_start
.globl embedded_bixby_model_file_it_it_end
.globl embedded_bixby_model_file_ko_kr_start
.globl embedded_bixby_model_file_ko_kr_end
.globl embedded_bixby_model_file_pt_br_start
.globl embedded_bixby_model_file_pt_br_end
.globl embedded_bixby_model_file_zh_cn_start
.globl embedded_bixby_model_file_zh_cn_end

.section .rodata
.balign 4

__ss_pcm_start:
/*
     .incbin TO_STRING(babble_background_10s.pcm)
*/
__ss_pcm_end:

.balign 4

embedded_bixby_model_file_default_start:
    .incbin TO_STRING(model_file/default/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_default_start + 0x8000
embedded_bixby_model_file_default_end:

embedded_bixby_model_file_de_de_start:
    .incbin TO_STRING(model_file/de_de/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_de_de_start + 0x8000
embedded_bixby_model_file_de_de_end:

embedded_bixby_model_file_en_gb_start:
    .incbin TO_STRING(model_file/en_gb/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_en_gb_start + 0x8000
embedded_bixby_model_file_en_gb_end:

embedded_bixby_model_file_en_us_start:
    .incbin TO_STRING(model_file/en_us/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_en_us_start + 0x8000
embedded_bixby_model_file_en_us_end:

embedded_bixby_model_file_es_es_start:
    .incbin TO_STRING(model_file/es_es/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_es_es_start + 0x8000
embedded_bixby_model_file_es_es_end:

embedded_bixby_model_file_fr_fr_start:
    .incbin TO_STRING(model_file/fr_fr/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_fr_fr_start + 0x8000
embedded_bixby_model_file_fr_fr_end:

embedded_bixby_model_file_it_it_start:
    .incbin TO_STRING(model_file/it_it/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_it_it_start + 0x8000
embedded_bixby_model_file_it_it_end:

embedded_bixby_model_file_ko_kr_start:
    .incbin TO_STRING(model_file/ko_kr/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_ko_kr_start + 0x8000
embedded_bixby_model_file_ko_kr_end:

embedded_bixby_model_file_pt_br_start:
    .incbin TO_STRING(model_file/pt_br/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_pt_br_start + 0x8000
embedded_bixby_model_file_pt_br_end:

embedded_bixby_model_file_zh_cn_start:
    .incbin TO_STRING(model_file/zh_cn/buds_dsp_inv_hibixby.bin)
    . = embedded_bixby_model_file_zh_cn_start + 0x8000
embedded_bixby_model_file_zh_cn_end:

.end

