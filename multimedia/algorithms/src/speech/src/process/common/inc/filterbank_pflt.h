#ifndef FILTERBANK_PFLT_H
#define FILTERBANK_PFLT_H

#include "custom_allocator.h"

typedef struct {
	custom_allocator *allocator;

	short *bank_left;
	short *bank_right;
	float *filter_left;
	float *filter_right;
	float *scaling;
	int nb_banks;
	int len;
} FilterBank;

#ifdef __cplusplus
extern "C" {
#endif

FilterBank * filterbank_create_pflt(int banks, int sampling, int len, custom_allocator *allocator);

void filterbank_destroy_pflt(FilterBank *bank);

void filterbank_compute_bank_pflt(FilterBank *bank, float *ps, float *mel);

void filterbank_compute_psd_pflt(FilterBank *bank, float *mel, float *ps);

#ifdef __cplusplus
}
#endif

#endif
