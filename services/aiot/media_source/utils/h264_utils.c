#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "media_log.h"
#include "h264_utils.h"

#if 0
#include "BitVector.hh"
#include "Boolean.hh"
#if 0
static unsigned numDebugTabs = 1;
#define DEBUG_PRINT_TABS for (unsigned _i = 0; _i < numDebugTabs; ++_i) livePosixPrintf("\t")
#define DEBUG_PRINT(x) do { DEBUG_PRINT_TABS; livePosixPrintf("%s: %d\n", #x, x); } while (0)
#define DEBUG_STR(x) do { DEBUG_PRINT_TABS; livePosixPrintf("%s\n", x); } while (0)
class DebugTab {
public:
  DebugTab() {++numDebugTabs;}
  ~DebugTab() {--numDebugTabs;}
};
#define DEBUG_TAB DebugTab dummy
#else
#define DEBUG_PRINT(x) do {x = x;} while (0)
    // Note: the "x=x;" statement is intended to eliminate "unused variable" compiler warning messages
#define DEBUG_STR(x) do {} while (0)
#define DEBUG_TAB do {} while (0)
#endif
static unsigned cpb_removal_delay_length_minus1, dpb_output_delay_length_minus1;
static Boolean CpbDpbDelaysPresentFlag, pic_struct_present_flag;
static void analyze_hrd_parameters(BitVector& bv) {
  DEBUG_TAB;
  unsigned cpb_cnt_minus1 = bv.get_expGolomb();
  DEBUG_PRINT(cpb_cnt_minus1);
  unsigned bit_rate_scale = bv.getBits(4);
  DEBUG_PRINT(bit_rate_scale);
  unsigned cpb_size_scale = bv.getBits(4);
  DEBUG_PRINT(cpb_size_scale);
  for (unsigned SchedSelIdx = 0; SchedSelIdx <= cpb_cnt_minus1; ++SchedSelIdx) {
    DEBUG_TAB;
    DEBUG_PRINT(SchedSelIdx);
    unsigned bit_rate_value_minus1 = bv.get_expGolomb();
    DEBUG_PRINT(bit_rate_value_minus1);
    unsigned cpb_size_value_minus1 = bv.get_expGolomb();
    DEBUG_PRINT(cpb_size_value_minus1);
    Boolean cbr_flag = bv.get1BitBoolean();
    DEBUG_PRINT(cbr_flag);
  }
  unsigned initial_cpb_removal_delay_length_minus1 = bv.getBits(5);
  DEBUG_PRINT(initial_cpb_removal_delay_length_minus1);
  cpb_removal_delay_length_minus1 = bv.getBits(5);
  DEBUG_PRINT(cpb_removal_delay_length_minus1);
  dpb_output_delay_length_minus1 = bv.getBits(5);
  DEBUG_PRINT(dpb_output_delay_length_minus1);
  unsigned time_offset_length = bv.getBits(5);
  DEBUG_PRINT(time_offset_length);
}

static void analyze_vui_parameters(BitVector& bv,
                            unsigned& num_units_in_tick,
                            unsigned& time_scale)
{
  Boolean aspect_ratio_info_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(aspect_ratio_info_present_flag);
  if (aspect_ratio_info_present_flag) {
    DEBUG_TAB;
    unsigned aspect_ratio_idc = bv.getBits(8);
    DEBUG_PRINT(aspect_ratio_idc);
    if (aspect_ratio_idc == 255/*Extended_SAR*/) {
      bv.skipBits(32); // sar_width; sar_height
    }
  }
  Boolean overscan_info_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(overscan_info_present_flag);
  if (overscan_info_present_flag) {
    bv.skipBits(1); // overscan_appropriate_flag
  }
  Boolean video_signal_type_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(video_signal_type_present_flag);
  if (video_signal_type_present_flag) {
    DEBUG_TAB;
    bv.skipBits(4); // video_format; video_full_range_flag
    Boolean colour_description_present_flag = bv.get1BitBoolean();
    DEBUG_PRINT(colour_description_present_flag);
    if (colour_description_present_flag) {
      bv.skipBits(24); // colour_primaries; transfer_characteristics; matrix_coefficients
    }
  }
  Boolean chroma_loc_info_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(chroma_loc_info_present_flag);
  if (chroma_loc_info_present_flag) {
    (void)bv.get_expGolomb(); // chroma_sample_loc_type_top_field
    (void)bv.get_expGolomb(); // chroma_sample_loc_type_bottom_field
  }

  Boolean timing_info_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(timing_info_present_flag);
  if (timing_info_present_flag) {
    DEBUG_TAB;
    num_units_in_tick = bv.getBits(32);
    DEBUG_PRINT(num_units_in_tick);
    time_scale = bv.getBits(32);
    DEBUG_PRINT(time_scale);
    Boolean fixed_frame_rate_flag = bv.get1BitBoolean();
    DEBUG_PRINT(fixed_frame_rate_flag);
  }
  // The following is H.264 only: #####
  Boolean nal_hrd_parameters_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(nal_hrd_parameters_present_flag);
  if (nal_hrd_parameters_present_flag) analyze_hrd_parameters(bv);
  Boolean vcl_hrd_parameters_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(vcl_hrd_parameters_present_flag);
  if (vcl_hrd_parameters_present_flag) analyze_hrd_parameters(bv);
  CpbDpbDelaysPresentFlag = nal_hrd_parameters_present_flag || vcl_hrd_parameters_present_flag;
  if (CpbDpbDelaysPresentFlag) {
    bv.skipBits(1); // low_delay_hrd_flag
  }
  pic_struct_present_flag = bv.get1BitBoolean();
  DEBUG_PRINT(pic_struct_present_flag);
}


static unsigned removeH264or5EmulationBytes(uint8_t* to, unsigned toMaxSize,
                                     uint8_t const* from, unsigned fromSize) {
  unsigned toSize = 0;
  unsigned i = 0;
  while (i < fromSize && toSize+1 < toMaxSize) {
    if (i+2 < fromSize && from[i] == 0 && from[i+1] == 0 && from[i+2] == 3) {
      to[toSize] = to[toSize+1] = 0;
      toSize += 2;
      i += 3;
    } else {
      to[toSize] = from[i];
      toSize += 1;
      i += 1;
    }
  }

  return toSize;
}

static unsigned removeEmulationBytes(uint8_t* nalUnitCopy, unsigned maxSize, uint8_t* nalUnit, unsigned nalUnitSize)
{
    if(nalUnitCopy == NULL || maxSize == 0 || nalUnit == NULL || nalUnitSize == 0) {
        return 0;
    }
    return removeH264or5EmulationBytes(nalUnitCopy, maxSize, nalUnit, nalUnitSize);
}

#define SPS_MAX_SIZE            (256)

static void analyze_seq_parameter_set_data(unsigned& num_units_in_tick, unsigned& time_scale, uint8_t *spsNalUnit, unsigned spsNalUnitSize)
{
  num_units_in_tick = time_scale = 0; // default values

  // Begin by making a copy of the NAL unit data, removing any 'emulation prevention' bytes:
  uint8_t sps[SPS_MAX_SIZE];
  unsigned spsSize;
  spsSize = removeEmulationBytes(sps, sizeof(sps), spsNalUnit, spsNalUnitSize);

  BitVector bv(sps, 0, 8*spsSize);

  if (1) {
    bv.skipBits(8); // forbidden_zero_bit; nal_ref_idc; nal_unit_type
    unsigned profile_idc = bv.getBits(8);
    DEBUG_PRINT(profile_idc);
    unsigned constraint_setN_flag = bv.getBits(8); // also "reserved_zero_2bits" at end
    DEBUG_PRINT(constraint_setN_flag);
    unsigned level_idc = bv.getBits(8);
    DEBUG_PRINT(level_idc);
    unsigned seq_parameter_set_id = bv.get_expGolomb();
    DEBUG_PRINT(seq_parameter_set_id);
    if (profile_idc == 100 || profile_idc == 110 || profile_idc == 122
        || profile_idc == 244 || profile_idc == 44 || profile_idc == 83
        || profile_idc == 86 || profile_idc == 118 || profile_idc == 128 ) {
      DEBUG_TAB;
      unsigned chroma_format_idc = bv.get_expGolomb();
      DEBUG_PRINT(chroma_format_idc);
      if (chroma_format_idc == 3) {
        DEBUG_TAB;
        Boolean separate_colour_plane_flag = bv.get1BitBoolean();
        DEBUG_PRINT(separate_colour_plane_flag);
      }
      (void)bv.get_expGolomb(); // bit_depth_luma_minus8
      (void)bv.get_expGolomb(); // bit_depth_chroma_minus8
      bv.skipBits(1); // qpprime_y_zero_transform_bypass_flag
      Boolean seq_scaling_matrix_present_flag = bv.get1BitBoolean();
      DEBUG_PRINT(seq_scaling_matrix_present_flag);
      if (seq_scaling_matrix_present_flag) {
        for (int i = 0; i < ((chroma_format_idc != 3) ? 8 : 12); ++i) {
            DEBUG_TAB;
            DEBUG_PRINT(i);
            Boolean seq_scaling_list_present_flag = bv.get1BitBoolean();
            DEBUG_PRINT(seq_scaling_list_present_flag);
            if (seq_scaling_list_present_flag) {
                DEBUG_TAB;
                unsigned sizeOfScalingList = i < 6 ? 16 : 64;
                unsigned lastScale = 8;
                unsigned nextScale = 8;
                for (unsigned j = 0; j < sizeOfScalingList; ++j) {
                DEBUG_TAB;
                DEBUG_PRINT(j);
                DEBUG_PRINT(nextScale);
                if (nextScale != 0) {
                DEBUG_TAB;
                int delta_scale = bv.get_expGolombSigned();
                DEBUG_PRINT(delta_scale);
                nextScale = (lastScale + delta_scale + 256) % 256;
                }
                lastScale = (nextScale == 0) ? lastScale : nextScale;
                DEBUG_PRINT(lastScale);
                }
            }
        }
      }
    }
    unsigned log2_max_frame_num_minus4 = bv.get_expGolomb();
    DEBUG_PRINT(log2_max_frame_num_minus4);
    unsigned pic_order_cnt_type = bv.get_expGolomb();
    DEBUG_PRINT(pic_order_cnt_type);
    if (pic_order_cnt_type == 0) {
      DEBUG_TAB;
      unsigned log2_max_pic_order_cnt_lsb_minus4 = bv.get_expGolomb();
      DEBUG_PRINT(log2_max_pic_order_cnt_lsb_minus4);
    } else if (pic_order_cnt_type == 1) {
      DEBUG_TAB;
      bv.skipBits(1); // delta_pic_order_always_zero_flag
      (void)bv.get_expGolombSigned(); // offset_for_non_ref_pic
      (void)bv.get_expGolombSigned(); // offset_for_top_to_bottom_field
      unsigned num_ref_frames_in_pic_order_cnt_cycle = bv.get_expGolomb();
      DEBUG_PRINT(num_ref_frames_in_pic_order_cnt_cycle);
      for (unsigned i = 0; i < num_ref_frames_in_pic_order_cnt_cycle; ++i) {
        (void)bv.get_expGolombSigned(); // offset_for_ref_frame[i]
      }
    }
    unsigned max_num_ref_frames = bv.get_expGolomb();
    DEBUG_PRINT(max_num_ref_frames);
    Boolean gaps_in_frame_num_value_allowed_flag = bv.get1BitBoolean();
    DEBUG_PRINT(gaps_in_frame_num_value_allowed_flag);
    unsigned pic_width_in_mbs_minus1 = bv.get_expGolomb();
    DEBUG_PRINT(pic_width_in_mbs_minus1);
    unsigned pic_height_in_map_units_minus1 = bv.get_expGolomb();
    DEBUG_PRINT(pic_height_in_map_units_minus1);
    Boolean frame_mbs_only_flag = bv.get1BitBoolean();
    DEBUG_PRINT(frame_mbs_only_flag);
    if (!frame_mbs_only_flag) {
      bv.skipBits(1); // mb_adaptive_frame_field_flag
    }
    bv.skipBits(1); // direct_8x8_inference_flag
    Boolean frame_cropping_flag = bv.get1BitBoolean();
    DEBUG_PRINT(frame_cropping_flag);
    if (frame_cropping_flag) {
      (void)bv.get_expGolomb(); // frame_crop_left_offset
      (void)bv.get_expGolomb(); // frame_crop_right_offset
      (void)bv.get_expGolomb(); // frame_crop_top_offset
      (void)bv.get_expGolomb(); // frame_crop_bottom_offset
    }
    Boolean vui_parameters_present_flag = bv.get1BitBoolean();
    DEBUG_PRINT(vui_parameters_present_flag);
    if (vui_parameters_present_flag) {
      DEBUG_TAB;
      analyze_vui_parameters(bv, num_units_in_tick, time_scale);
    }
  }
}
#endif
// const uint8_t h264_sps_hdr0[4] = {0x0, 0x0, 0x1, 0x67};
const uint8_t h264_sps_hdr1[5] = {0x0, 0x0, 0x0, 0x1, SPS_FRAME};

// const uint8_t h264_pps_hdr0[4] = {0x0, 0x0, 0x1, 0x68};
const uint8_t h264_pps_hdr1[5] = {0x0, 0x0, 0x0, 0x1, PPS_FRAME};

int h264GetFrameRate(uint8_t* sps, unsigned size)
{
  #if 0
    unsigned num_units_in_tick = 0, time_scale = 0;
    if(sps[0] == SPS_FRAME) {
        analyze_seq_parameter_set_data(num_units_in_tick, time_scale, sps, size);
    } else if(memcmp(sps, h264_sps_hdr1 , sizeof(h264_sps_hdr1)) == 0) {
        analyze_seq_parameter_set_data(num_units_in_tick, time_scale, sps + sizeof(h264_sps_hdr1) - 1, size - sizeof(h264_sps_hdr1) + 1);
    }

    if(time_scale == 0 || num_units_in_tick == 0) {
        return 0;
    }

    return time_scale/(2*num_units_in_tick);
    #else
    (void)sps;
    (void)size;
    return 0;
    #endif
}


int find_I_frame(unsigned char *data, int size)
{
    int i;
    unsigned char I_header[] = {0x00, 0x00, 0x01, 0x65};
    // liveHexDump((char*)"Frame", data, 64);
    for (i = 0; i < size - 5; i++) {
        if (data[i] == I_header[0] && data[i+1] == I_header[1] &&
            data[i+2] == I_header[2] && data[i+3] == I_header[3]) {
            DBG_LOG_D("Find I Frame");
            return i;
        }
    }
    DBG_LOG_D("I Frame Not Found.");
    return -1;
}

static int find_frame_postion_by_type(unsigned char *data, int size, int type)
{
    unsigned char header[] = {0x00, 0x00, 0x00, 0x01, 0x00};
    header[4] = type & 0xFF;
    int i;
    for (i = 0; i < size - 5; i++) {
        if (data[i] == header[0] && data[i+1] == header[1]
            && data[i+2] == header[2] && data[i+3] == header[3]
            && data[i+4] == header[4])
        {
            return i;
        }
    }
    DBG_LOG_D("%#x Frame Not Found.", type & 0xFF);
    return -1;
}

int find_pps_frame(unsigned char *data, int size)
{
    return find_frame_postion_by_type(data, size, PPS_FRAME);
}

int find_sps_frame(unsigned char *data, int size)
{
    return find_frame_postion_by_type(data, size, SPS_FRAME);
}

int getFrameType(uint8_t *frame, int size)
{
    unsigned char h264_header[] = {0x00, 0x00, 0x00, 0x01};
    if (frame[0] == h264_header[0] && frame[1] == h264_header[1] &&
        frame[2] == h264_header[2] && frame[3] == h264_header[3]) {

        if(frame[4] == 0x67) {
            DBG_LOG_D("SPS Frame");
            return SPS_FRAME;
        } else if( frame[4] == 0x41) {
            DBG_LOG_D("P Frame");
            return P_FRAME;
        } else if( frame[4] == 0x68) {
            DBG_LOG_D("PPS Frame");
            return PPS_FRAME;
        } else if(  frame[4] == 0x65) {
            DBG_LOG_D("I Frame");
            return I_FRAME;
        }
        return UNKNOWN_FRAME;
    }
    return UNKNOWN_FRAME;
}