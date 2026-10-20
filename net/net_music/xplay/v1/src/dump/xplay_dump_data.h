#ifndef _XPLAY_DUMP_DATA_H_
#define _XPLAY_DUMP_DATA_H_

int xplay_dump_data_set_enable(int enable);
int xplay_dump_data(char* tag, uint8_t* data, uint32_t len);
int xplay_dump_data_set(char* key, void* value);

#endif  // _XPLAY_DUMP_DATA_H_
