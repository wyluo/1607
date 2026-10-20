#ifndef _CH_TYPE_H_
#define _CH_TYPE_H_

typedef enum {
    CH_TYPE_UNKNOWN,
    CH_TYPE_SOURCE,
    CH_TYPE_LEFT,
    CH_TYPE_RIGHT,
    CH_TYPE_STEREO,
    CH_TYPE_MULTI_CH_0,
    CH_TYPE_MULTI_CH_1,
    CH_TYPE_MULTI_CH_2,
    CH_TYPE_MULTI_CH_3,
    CH_TYPE_MULTI_CH_4,
    CH_TYPE_MULTI_CH_5,
    CH_TYPE_MULTI_CH_6,
    CH_TYPE_MULTI_CH_7,
    CH_TYPE_MULTI_CH_8,
    CH_TYPE_MULTI_CH_9,
    CH_TYPE_MULTI_CH_10,
    CH_TYPE_MULTI_CH_11,
    CH_TYPE_MULTI_CH_12,
    CH_TYPE_MULTI_CH_13,
    CH_TYPE_MULTI_CH_14,
    CH_TYPE_MULTI_CH_15,
    CH_TYPE_5_1,
    CH_TYPE_7_1,
    CH_TYPE_EXTRACT_0_1,
    CH_TYPE_EXTRACT_2_3,
    CH_TYPE_EXTRACT_4_5,
    CH_TYPE_EXTRACT_6_7,
    CH_TYPE_EXTRACT_8_9,
    CH_TYPE_EXTRACT_10_11,
    CH_TYPE_EXTRACT_12_13,
    CH_TYPE_EXTRACT_14_15,
    CH_TYPE_EXTRACT_0_1_2_3,
    CH_TYPE_MAX,
} ch_type_e;

const char *ch_type_to_string(ch_type_e ch_type);
ch_type_e ch_type_convert_from_string(const char* str);
int ch_type_convert_from_string2(char *ch_str, ch_type_e *ch_type);
int ch_type_to_ch_num(ch_type_e ch_type, int src_ch);
int ch_type_is_valid(ch_type_e ch_type);

#endif  // _CH_TYPE_H_