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
#include "unistd.h"
#include <sys/ioctl.h>
#include <alsa/asoundlib.h>
#include <alsa/pcm_external.h>
#include "nuttx/audio/audio.h"

typedef struct snd_pcm_besnuttx {
	snd_pcm_ioplug_t io;
	char *device;
	int fd;
	int fragment_set;
	int format;
	unsigned int period_shift;
	unsigned int periods;
	unsigned int frame_bytes;
    unsigned int write_byte;
} snd_pcm_besnuttx_t;

static snd_pcm_sframes_t besnuttx_write(snd_pcm_ioplug_t *io,
				   const snd_pcm_channel_area_t *areas,
				   snd_pcm_uframes_t offset,
				   snd_pcm_uframes_t size)
{
    SNDERR("DEBUG !! areas=0x%x,%d,%d,offset=%d,size=%d",areas->addr,areas->first,areas->step,offset,size);
	snd_pcm_besnuttx_t *besnuttx = io->private_data;
	const char *buf;
	ssize_t result;

	/* we handle only an interleaved buffer */
	buf = (char *)areas->addr + (areas->first + areas->step * offset) / 8;
	size *= besnuttx->frame_bytes;
	result = write(besnuttx->fd, buf, size);
	if (result <= 0)
		return result;
    besnuttx->write_byte += result;
	return result / besnuttx->frame_bytes;
}

static snd_pcm_sframes_t besnuttx_read(snd_pcm_ioplug_t *io,
				  const snd_pcm_channel_area_t *areas,
				  snd_pcm_uframes_t offset,
				  snd_pcm_uframes_t size)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;
	char *buf;
	ssize_t result;

	/* we handle only an interleaved buffer */
	buf = (char *)areas->addr + (areas->first + areas->step * offset) / 8;
	size *= besnuttx->frame_bytes;
	result = read(besnuttx->fd, buf, size);
	if (result <= 0)
		return result;
	return result / besnuttx->frame_bytes;
}

static snd_pcm_sframes_t besnuttx_pointer(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;
    struct ap_buffer_info_s  buf_info;
	int ptr;
    SNDERR("DEBUG !! appl_ptr=%d,hw_ptr=%d",io->appl_ptr,io->hw_ptr);

	if (ioctl(besnuttx->fd, AUDIOIOC_GETBUFFERINFO, &buf_info) < 0) {
		fprintf(stderr, "*** besnuttx: besnuttx_pointer error\n");
		return 0;
	}
	ptr = snd_pcm_bytes_to_frames(io->pcm, besnuttx->write_byte);
	return ptr;
}

static int besnuttx_start(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;
	int tmp = 0;
	if (ioctl(besnuttx->fd, AUDIOIOC_START, &tmp) < 0) {
		fprintf(stderr, "*** besnuttx: trigger failed\n");
		if (io->stream == SND_PCM_STREAM_CAPTURE)
			/* fake read to trigger */
			read(besnuttx->fd, &tmp, 0);
	}
	return 0;
}

static int besnuttx_stop(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;
	int tmp = 0;

	ioctl(besnuttx->fd, AUDIOIOC_STOP, &tmp);
	return 0;
}

static int besnuttx_drain(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;

	if (io->stream == SND_PCM_STREAM_PLAYBACK)
		ioctl(besnuttx->fd, AUDIOIOC_HWRESET);
	return 0;
}

static int besnuttx_prepare(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;
	int tmp;

	ioctl(besnuttx->fd, AUDIOIOC_HWRESET);
    
	ioctl(besnuttx->fd, AUDIOIOC_RESERVE);
    struct audio_caps_desc_s cap_desc;
    cap_desc.caps.ac_len            = sizeof(struct audio_caps_s);
    cap_desc.caps.ac_type           = AUDIO_TYPE_OUTPUT;
    cap_desc.caps.ac_channels       = io->channels;
    cap_desc.caps.ac_controls.hw[0] = io->rate;
    cap_desc.caps.ac_controls.b[3]  = io->rate >> 16;
    if (besnuttx->format >= SND_PCM_FORMAT_S8 && besnuttx->format <= SND_PCM_FORMAT_U8)
        cap_desc.caps.ac_controls.b[2]  = 8;
    else if (besnuttx->format >= SND_PCM_FORMAT_S16_LE && besnuttx->format <= SND_PCM_FORMAT_U16_BE)
        cap_desc.caps.ac_controls.b[2]  = 16;
    else if (besnuttx->format >= SND_PCM_FORMAT_S24_3LE && besnuttx->format <= SND_PCM_FORMAT_U18_3BE)
        cap_desc.caps.ac_controls.b[2]  = 24;
    else if (besnuttx->format >= SND_PCM_FORMAT_S24_LE && besnuttx->format <= SND_PCM_FORMAT_U32_BE)
        cap_desc.caps.ac_controls.b[2]  = 32;
    
	if (ioctl(besnuttx->fd, AUDIOIOC_CONFIGURE, (unsigned long)&cap_desc) < 0) {
		perror("SNDCTL_DSP_CHANNELS");
		return -EINVAL;
	}
	return 0;
}

static int besnuttx_hw_params(snd_pcm_ioplug_t *io,
			 snd_pcm_hw_params_t *params ATTRIBUTE_UNUSED)
{
    SNDERR("DEBUG !!access=%d,format=%d,channel=%d,rate=%d,period_size=%d,buffer_size=%d",
        io->access,io->format,io->channels,io->rate,io->period_size,io->buffer_size);
	snd_pcm_besnuttx_t *besnuttx = io->private_data;
	int i, tmp, err;
	unsigned int period_bytes;
	long oflags, flags;

	besnuttx->frame_bytes = (snd_pcm_format_physical_width(io->format) * io->channels) / 8;
    besnuttx->format = io->format;
	period_bytes = io->period_size * besnuttx->frame_bytes;
	besnuttx->period_shift = 0;
	for (i = 31; i >= 4; i--) {
		if (period_bytes & (1U << i)) {
			besnuttx->period_shift = i;
			break;
		}
	}
	if (! besnuttx->period_shift) {
		fprintf(stderr, "*** besnuttx: invalid period size %d\n", (int)io->period_size);
		return -EINVAL;
	}
	besnuttx->periods = io->buffer_size / io->period_size;
	return 0;
}

#define ARRAY_SIZE(ary)	(sizeof(ary)/sizeof(ary[0]))

static int besnuttx_hw_constraint(snd_pcm_besnuttx_t *besnuttx)
{
    SNDERR("DEBUG !!");

#if 1
	snd_pcm_ioplug_t *io = &besnuttx->io; 
	static const snd_pcm_access_t access_list[] = {
		SND_PCM_ACCESS_RW_INTERLEAVED,
		//SND_PCM_ACCESS_MMAP_INTERLEAVED
	};
	unsigned int format[] = {
        SND_PCM_FORMAT_S16_LE,SND_PCM_FORMAT_S16_BE,SND_PCM_FORMAT_U16_LE,SND_PCM_FORMAT_U16_BE,
    };
	unsigned int nchannels;
	unsigned int channel[6];
	/* period and buffer bytes must be power of two */
	static const unsigned int bytes_list[] = {
		1U<<8, 1U<<9, 1U<<10, 1U<<11, 1U<<12, 1U<<13, 1U<<14, 1U<<15,
		1U<<16, 1U<<17, 1U<<18, 1U<<19, 1U<<20, 1U<<21, 1U<<22, 1U<<23
	};
	int i, err, tmp;

	/* check trigger */

	/* access type - interleaved only */
	if ((err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_ACCESS,
						 ARRAY_SIZE(access_list), access_list)) < 0)
		return err;
	/* supported formats */
	if ((err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_FORMAT,
						 ARRAY_SIZE(format), format)) < 0)
		return err;
	/* supported channels */
	nchannels = 0;
	if (! nchannels) /* assume 2ch stereo */
		err = snd_pcm_ioplug_set_param_minmax(io, SND_PCM_IOPLUG_HW_CHANNELS,
						      1, 2);
	else
		err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_CHANNELS,
						    nchannels, channel);
	if (err < 0)
		return err;

	/* supported rates */
	/* FIXME: should query? */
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
	if (err < 0)
		return err;
#endif
	return 0;
}


static int besnuttx_close(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besnuttx_t *besnuttx = io->private_data;

	close(besnuttx->fd);
	free(besnuttx->device);
	free(besnuttx);
	return 0;
}

static const snd_pcm_ioplug_callback_t besnuttx_playback_callback = {
	.start = besnuttx_start,
	.stop = besnuttx_stop,
	.transfer = besnuttx_write,
	.pointer = besnuttx_pointer,
	.close = besnuttx_close,
	.hw_params = besnuttx_hw_params,
	.prepare = besnuttx_prepare,
	.drain = besnuttx_drain,
};

static const snd_pcm_ioplug_callback_t besnuttx_capture_callback = {
	.start = besnuttx_start,
	.stop = besnuttx_stop,
	.transfer = besnuttx_read,
	.pointer = besnuttx_pointer,
	.close = besnuttx_close,
	.hw_params = besnuttx_hw_params,
	.prepare = besnuttx_prepare,
	.drain = besnuttx_drain,
};


SND_PCM_PLUGIN_DEFINE_FUNC(besnuttx)
{
    SNDERR("DEBUG !!");

	snd_config_iterator_t i, next;
	const char *device = "/dev/pcm0";
	int err;
	snd_pcm_besnuttx_t *besnuttx;
	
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

	besnuttx = calloc(1, sizeof(*besnuttx));
	if (! besnuttx) {
		SNDERR("cannot allocate");
		return -ENOMEM;
	}

	besnuttx->device = strdup(device);
	if (besnuttx->device == NULL) {
		SNDERR("cannot allocate");
		free(besnuttx);
		return -ENOMEM;
	}
	besnuttx->fd = open(device, stream == SND_PCM_STREAM_PLAYBACK ?
		       O_WRONLY : O_RDONLY);
	if (besnuttx->fd < 0) {
		err = -errno;
		SNDERR("Cannot open device %s", device);
		goto error;
	}

	besnuttx->io.version = SND_PCM_IOPLUG_VERSION;
	besnuttx->io.name = "ALSA <-> BES PCM I/O Plugin";
	besnuttx->io.poll_fd = besnuttx->fd;
	besnuttx->io.poll_events = stream == SND_PCM_STREAM_PLAYBACK ? POLLOUT : POLLIN;
	besnuttx->io.mmap_rw = 0;
	besnuttx->io.callback = stream == SND_PCM_STREAM_PLAYBACK ?
		&besnuttx_playback_callback : &besnuttx_capture_callback;
	besnuttx->io.private_data = besnuttx;

	err = snd_pcm_ioplug_create(&besnuttx->io, name, stream, mode);
	if (err < 0)
		goto error;

	if ((err = besnuttx_hw_constraint(besnuttx)) < 0) {
		snd_pcm_ioplug_delete(&besnuttx->io);
		return err;
	}

	*pcmp = besnuttx->io.pcm;
	return 0;

 error:
	if (besnuttx->fd >= 0)
		close(besnuttx->fd);
	free(besnuttx->device);
	free(besnuttx);
	return err;
}

SND_PCM_PLUGIN_SYMBOL(besnuttx);
