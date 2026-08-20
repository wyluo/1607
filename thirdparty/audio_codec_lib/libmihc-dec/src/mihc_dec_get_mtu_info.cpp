#include "mihc_dec_get_mtu_info.h"

void mihc_dec_get_mtu_info(uint8_t mtu_packet[], int32_t mtu_len, MIHC_MTU_INFO *mihc_mtu_info, int dec_ver){
	int header_len = 2;

	uint8_t *packet_data  = mtu_packet;
	int32_t  get_len_total = 0;

	mihc_mtu_info->frame_num = (packet_data[0] >> 2) & 0x0F;
	mihc_mtu_info->seque_num = (int32_t)packet_data[1];
	// mihc_mtu_info->latency = mtu_packet[0] & 0x03;  // if need

	packet_data = packet_data + header_len;
	get_len_total += header_len;

	for(int i = 0; i < mihc_mtu_info->frame_num; i++){
		if(dec_ver == 1){
			mihc_mtu_info->sub_len[i] = packet_data[0] | (packet_data[1] << 8);           // 适配1.0版本解包
		}else if(dec_ver == 2){
			mihc_mtu_info->sub_len[i] = ((packet_data[1] & 0x0F) << 8) | packet_data[2];  // 适配2.0版本解包
		}

		packet_data = packet_data + mihc_mtu_info->sub_len[i];

		get_len_total += mihc_mtu_info->sub_len[i];
	}

	if(get_len_total != mtu_len){
		mihc_mtu_info->ok = 0;
	}else{
		mihc_mtu_info->ok = 1;
	}
}

    