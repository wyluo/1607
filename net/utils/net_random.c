#include "net_defs.h"
#include "net_random.h"
#include "hal_trace.h"
#include "hal_timer.h"

#define RAND_MAX 0x7FFFFFFF

static unsigned int rand(void)
{
	uint64_t seed = hal_sys_timer_get();
	//Based on Knuth "The Art of Computer Programming"
	seed = seed * 1103515245L + 12345;
	return ( (unsigned int) (seed / 65536) % (RAND_MAX) );
}

void get_random_bytes(void *buf, int nbytes)
{
	uint32_t rand_data;
	uint32_t i_count = 0, c_count = 0, i = 0;
	uint32_t index = 0;

	i_count = nbytes / 4;
	c_count = nbytes % 4;

	for (i = 0; i < i_count; i++) {
		rand_data = rand() + i * 0x12345;
		memcpy(buf + 4 * index, (char *)&rand_data, 4);
		index ++;
	}

	if (c_count > 0) {
		rand_data = rand() + i * 0x12345;
		memcpy(buf + 4 * index, (char *)&rand_data, c_count);
	}
}

u32 random32(void)
{
	return rand();
}

