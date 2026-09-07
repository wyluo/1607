/***************************************************************************
 *
 * Copyright 2015-2020 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#include <stdio.h>
#include <sys/ioctl.h>
#include <alsa/asoundlib.h>
#include <alsa/pcm_external.h>
#include "alsa.h"
typedef struct snd_pcm_besaudio {
	snd_pcm_ioplug_t io;
	char *device;
	alsa_handle_t *handle;
	int fragment_set;
    int type;
	int caps;
	int format;
	unsigned int period_shift;
	unsigned int periods;
	unsigned int frame_bytes;
} snd_pcm_besaudio_t;

static uint32_t write_byte = 0;
static snd_pcm_sframes_t besaudio_write(snd_pcm_ioplug_t *io,
				   const snd_pcm_channel_area_t *areas,
				   snd_pcm_uframes_t offset,
				   snd_pcm_uframes_t size)
{
    SNDERR("DEBUG !!");
	snd_pcm_besaudio_t *besaudio = io->private_data;
	const char *buf;
	ssize_t result;

	/* we handle only an interleaved buffer */
	buf = (char *)areas->addr + (areas->first + areas->step * offset) / 8;
	size *= besaudio->frame_bytes;
	result = alsa_write(besaudio->handle, buf, size);
	if (result <= 0)
		return result;
    write_byte+=result;
	return result / besaudio->frame_bytes;
}

static snd_pcm_sframes_t besaudio_read(snd_pcm_ioplug_t *io,
				  const snd_pcm_channel_area_t *areas,
				  snd_pcm_uframes_t offset,
				  snd_pcm_uframes_t size)
{
    SNDERR("DEBUG !!");
#if 0
	snd_pcm_besaudio_t *besaudio = io->private_data;
	char *buf;
	ssize_t result;

	/* we handle only an interleaved buffer */
	buf = (char *)areas->addr + (areas->first + areas->step * offset) / 8;
	size *= besaudio->frame_bytes;
	result = read(besaudio->fd, buf, size);
	if (result <= 0)
		return result;
	return result / besaudio->frame_bytes;
#else
    return 0;
#endif
}

static snd_pcm_sframes_t besaudio_pointer(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !! appl_ptr=%d,hw_ptr=%d",io->appl_ptr,io->hw_ptr);

	snd_pcm_besaudio_t *besaudio = io->private_data;
	int ptr;
	ptr = snd_pcm_bytes_to_frames(io->pcm, write_byte);
	return ptr;
}

static int besaudio_start(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besaudio_t *besaudio = io->private_data;
    alsa_start(besaudio->handle);
	return 0;
}

static int besaudio_stop(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");
	snd_pcm_besaudio_t *besaudio = io->private_data;
	int tmp = 0;
	alsa_stop(besaudio->handle);
	return 0;
}

static int besaudio_drain(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besaudio_t *besaudio = io->private_data;
	return 0;
}

static int besaudio_prepare(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");
	return 0;
}
#define RESAMPLE_PLAY_SAMPLE_RATE   (44100)
#define RESAMPLE_PLAY_CHANNELS_NUM  (1)
#define RESAMPLE_PLAY_BUF_SIZE      (1024)

static int besaudio_hw_params(snd_pcm_ioplug_t *io,
			 snd_pcm_hw_params_t *params ATTRIBUTE_UNUSED)
{
	snd_pcm_besaudio_t *besaudio = io->private_data;
	int i, tmp, err;
	unsigned int period_bytes;
	long oflags, flags;
    SNDERR("DEBUG format=%d,channels=%d,period_size=%d,buffer_size=%d",io->format,io->channels,io->period_size,io->buffer_size);
	besaudio->frame_bytes = (snd_pcm_format_physical_width(io->format) * io->channels) / 8;
	period_bytes = io->period_size * besaudio->frame_bytes;
	besaudio->period_shift = 0;
	for (i = 31; i >= 4; i--) {
		if (period_bytes & (1U << i)) {
			besaudio->period_shift = i;
			break;
		}
	}
	if (! besaudio->period_shift) {
		fprintf(stderr, "*** besaudio: invalid period size %d\n", (int)io->period_size);
		return -EINVAL;
	}
	besaudio->periods = io->buffer_size / io->period_size;
    alsa_mode_t mode = besaudio->type == SND_PCM_STREAM_PLAYBACK ? ALSA_MODE_OUT : ALSA_MODE_IN;
    alsa_pcm_format_t format = ALSA_PCM_FORMAT_S16_LE;
    if (io->format >= SND_PCM_FORMAT_S8 && io->format <= SND_PCM_FORMAT_U8)
        format = ALSA_PCM_FORMAT_S8;
    else if (io->format >= SND_PCM_FORMAT_S16_LE && io->format <= SND_PCM_FORMAT_U16_BE)
        format = ALSA_PCM_FORMAT_S16_LE;
    else if (io->format >= SND_PCM_FORMAT_S24_LE && io->format <= SND_PCM_FORMAT_U24_BE)
        format = ALSA_PCM_FORMAT_S24_LE;
    else if (io->format >= SND_PCM_FORMAT_S32_LE && io->format <= SND_PCM_FORMAT_U32_BE)
        format = ALSA_PCM_FORMAT_S32_LE;
    besaudio->handle = alsa_open(mode, io->rate, io->channels, format);
	if (!besaudio->handle) {
		err = -errno;
		SNDERR("Cannot open device");
	}
	besaudio->fragment_set = 1;


	return 0;
}

#define ARRAY_SIZE(ary)	(sizeof(ary)/sizeof(ary[0]))

static int besaudio_hw_constraint(snd_pcm_besaudio_t *besaudio)
{
    SNDERR("DEBUG !!");
#if 0
	snd_pcm_ioplug_t *io = &besaudio->io; 
	static const snd_pcm_access_t access_list[] = {
		SND_PCM_ACCESS_RW_INTERLEAVED,
		SND_PCM_ACCESS_MMAP_INTERLEAVED
	};
	unsigned int nformats;
	unsigned int format[5];
	unsigned int nchannels;
	unsigned int channel[6];
	/* period and buffer bytes must be power of two */
	static const unsigned int bytes_list[] = {
		1U<<8, 1U<<9, 1U<<10, 1U<<11, 1U<<12, 1U<<13, 1U<<14, 1U<<15,
		1U<<16, 1U<<17, 1U<<18, 1U<<19, 1U<<20, 1U<<21, 1U<<22, 1U<<23
	};
	int i, err, tmp;

	/* access type - interleaved only */
	if ((err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_ACCESS,
						 ARRAY_SIZE(access_list), access_list)) < 0)
		return err;

	/* supported formats */
	nformats = 0;
	format[nformats++] = SND_PCM_FORMAT_U16;
	format[nformats++] = SND_PCM_FORMAT_S16;
	format[nformats++] = SND_PCM_FORMAT_U24;
	format[nformats++] = SND_PCM_FORMAT_S24;
	if ((err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_FORMAT,
						 nformats, format)) < 0)
		return err;
	
	/* supported channels */
	nchannels = 0;
	if (! nchannels) /* assume 2ch stereo */
		err = snd_pcm_ioplug_set_param_minmax(io, SND_PCM_IOPLUG_HW_CHANNELS,
						      2, 2);
	else
		err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_CHANNELS,
						    nchannels, channel);
	if (err < 0)
		return err;

	/* supported rates */
	err = snd_pcm_ioplug_set_param_minmax(io, SND_PCM_IOPLUG_HW_RATE, 8000, 480000);
	if (err < 0)
		return err;

	/* period size (in power of two) */
	err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_PERIOD_BYTES,
					    ARRAY_SIZE(bytes_list), bytes_list);
	if (err < 0)
		return err;
	/* periods */
	err = snd_pcm_ioplug_set_param_minmax(io, SND_PCM_IOPLUG_HW_PERIODS, 2, 1024);
	if (err < 0)
		return err;
	/* buffer size (in power of two) */
	err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_BUFFER_BYTES,
					    ARRAY_SIZE(bytes_list), bytes_list);
    
    SNDERR("DEBUG !! err=%d",err);
	if (err < 0)
		return err;
 #endif
	return 0;
}


static int besaudio_close(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besaudio_t *besaudio = io->private_data;

	alsa_close(besaudio->handle);
	free(besaudio->device);
	free(besaudio);
	return 0;
}

static const snd_pcm_ioplug_callback_t besaudio_playback_callback = {
	.start = besaudio_start,
	.stop = besaudio_stop,
	.transfer = besaudio_write,
	.pointer = besaudio_pointer,
	.close = besaudio_close,
	.hw_params = besaudio_hw_params,
	.prepare = besaudio_prepare,
	.drain = besaudio_drain,
};

static const snd_pcm_ioplug_callback_t besaudio_capture_callback = {
	.start = besaudio_start,
	.stop = besaudio_stop,
	.transfer = besaudio_read,
	.pointer = besaudio_pointer,
	.close = besaudio_close,
	.hw_params = besaudio_hw_params,
	.prepare = besaudio_prepare,
	.drain = besaudio_drain,
};


SND_PCM_PLUGIN_DEFINE_FUNC(besaudio)
{
    SNDERR("DEBUG !!");

	snd_config_iterator_t i, next;
	const char *device = "besaudio";
	int err;
	snd_pcm_besaudio_t *besaudio;
	
	snd_config_for_each(i, next, conf) {
		snd_config_t *n = snd_config_iterator_entry(i);
		const char *id;
		if (snd_config_get_id(n, &id) < 0)
			continue;
		if (strcmp(id, "comment") == 0 || strcmp(id, "type") == 0 || strcmp(id, "hint") == 0)
			continue;
		if (strcmp(id, "device") == 0) {
			if (snd_config_get_string(n, &device) < 0) {
				SNDERR("Invalid type for %s", id);
				return -EINVAL;
			}
			continue;
		}
		SNDERR("Unknown field %s", id);
		return -EINVAL;
	}

	besaudio = calloc(1, sizeof(*besaudio));
	if (! besaudio) {
		SNDERR("cannot allocate");
		return -ENOMEM;
	}
    SNDERR("device: %s", device);
	besaudio->device = strdup(device);
	if (besaudio->device == NULL) {
		SNDERR("cannot allocate");
		free(besaudio);
		return -ENOMEM;
	}

	besaudio->io.version = SND_PCM_IOPLUG_VERSION;
	besaudio->io.name = "ALSA <-> BES PCM I/O Plugin";
	besaudio->io.poll_fd = -1;
	besaudio->io.poll_events = stream == SND_PCM_STREAM_PLAYBACK ? POLLOUT : POLLIN;
	besaudio->io.mmap_rw = 0;
	besaudio->io.callback = stream == SND_PCM_STREAM_PLAYBACK ?
		&besaudio_playback_callback : &besaudio_capture_callback;
	besaudio->io.private_data = besaudio;
    besaudio->type = stream;
	err = snd_pcm_ioplug_create(&besaudio->io, name, stream, mode);
	if (err < 0)
		goto error;

	if ((err = besaudio_hw_constraint(besaudio)) < 0) {
		snd_pcm_ioplug_delete(&besaudio->io);
		return err;
	}

	*pcmp = besaudio->io.pcm;
	return 0;

 error:
	if (besaudio->handle != 0)
		alsa_close(besaudio->handle);
	free(besaudio->device);
	free(besaudio);
	return err;
}

SND_PCM_PLUGIN_SYMBOL(besaudio);
