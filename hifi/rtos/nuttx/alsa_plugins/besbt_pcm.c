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
#include "nuttx/audio/audio.h"

typedef struct snd_pcm_besbt {
	snd_pcm_ioplug_t io;
	char *device;
	int fd;
	int fragment_set;
	int caps;
	int format;
	unsigned int period_shift;
	unsigned int periods;
	unsigned int frame_bytes;
} snd_pcm_besbt_t;

static snd_pcm_sframes_t besbt_write(snd_pcm_ioplug_t *io,
				   const snd_pcm_channel_area_t *areas,
				   snd_pcm_uframes_t offset,
				   snd_pcm_uframes_t size)
{
    SNDERR("DEBUG !!");
	snd_pcm_besbt_t *besbt = io->private_data;
	const char *buf;
	ssize_t result;

	/* we handle only an interleaved buffer */
	buf = (char *)areas->addr + (areas->first + areas->step * offset) / 8;
	size *= besbt->frame_bytes;
	result = write(besbt->fd, buf, size);
	if (result <= 0)
		return result;
	return result / besbt->frame_bytes;
}

static snd_pcm_sframes_t besbt_read(snd_pcm_ioplug_t *io,
				  const snd_pcm_channel_area_t *areas,
				  snd_pcm_uframes_t offset,
				  snd_pcm_uframes_t size)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;
	char *buf;
	ssize_t result;

	/* we handle only an interleaved buffer */
	buf = (char *)areas->addr + (areas->first + areas->step * offset) / 8;
	size *= besbt->frame_bytes;
	result = read(besbt->fd, buf, size);
	if (result <= 0)
		return result;
	return result / besbt->frame_bytes;
}

static snd_pcm_sframes_t besbt_pointer(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;
    struct ap_buffer_info_s  buf_info;
	int ptr;

	if (ioctl(besbt->fd, AUDIOIOC_GETBUFFERINFO, &buf_info) < 0) {
		fprintf(stderr, "*** besbt: besbt_pointer error\n");
		return 0;
	}
	ptr = snd_pcm_bytes_to_frames(io->pcm, buf_info.nbuffers);
	return ptr;
}

static int besbt_start(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;
	int tmp = 0;
	if (ioctl(besbt->fd, AUDIOIOC_START, &tmp) < 0) {
		fprintf(stderr, "*** besbt: trigger failed\n");
		if (io->stream == SND_PCM_STREAM_CAPTURE)
			/* fake read to trigger */
			read(besbt->fd, &tmp, 0);
	}
	return 0;
}

static int besbt_stop(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;
	int tmp = 0;

	ioctl(besbt->fd, AUDIOIOC_STOP, &tmp);
	return 0;
}

static int besbt_drain(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;

	if (io->stream == SND_PCM_STREAM_PLAYBACK)
		ioctl(besbt->fd, AUDIOIOC_HWRESET);
	return 0;
}

static int besbt_prepare(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;
	int tmp;

	ioctl(besbt->fd, AUDIOIOC_HWRESET);
    
	ioctl(besbt->fd, AUDIOIOC_RESERVE);
    struct audio_caps_desc_s cap_desc;
    cap_desc.caps.ac_len            = sizeof(struct audio_caps_s);
    cap_desc.caps.ac_type           = AUDIO_TYPE_OUTPUT;
    cap_desc.caps.ac_channels       = io->channels;
    cap_desc.caps.ac_controls.hw[0] = io->rate;
    cap_desc.caps.ac_controls.b[3]  = io->rate >> 16;
    if (besbt->format >= SND_PCM_FORMAT_S8 && besbt->format <= SND_PCM_FORMAT_U8)
        cap_desc.caps.ac_controls.b[2]  = 8;
    else if (besbt->format >= SND_PCM_FORMAT_S16_LE && besbt->format <= SND_PCM_FORMAT_U16_BE)
        cap_desc.caps.ac_controls.b[2]  = 16;
    else if (besbt->format >= SND_PCM_FORMAT_S24_LE && besbt->format <= SND_PCM_FORMAT_U24_BE)
        cap_desc.caps.ac_controls.b[2]  = 24;
    else if (besbt->format >= SND_PCM_FORMAT_S32_LE && besbt->format <= SND_PCM_FORMAT_U32_BE)
        cap_desc.caps.ac_controls.b[2]  = 32;
    
	if (ioctl(besbt->fd, AUDIOIOC_CONFIGURE, (unsigned long)&cap_desc) < 0) {
		perror("SNDCTL_DSP_CHANNELS");
		return -EINVAL;
	}
	return 0;
}

static int besbt_hw_params(snd_pcm_ioplug_t *io,
			 snd_pcm_hw_params_t *params ATTRIBUTE_UNUSED)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;
	int i, tmp, err;
	unsigned int period_bytes;
	long oflags, flags;

	besbt->frame_bytes = (snd_pcm_format_physical_width(io->format) * io->channels) / 8;
	switch (io->format) {
	case SND_PCM_FORMAT_U8:
		besbt->format = SND_PCM_FORMAT_U8;
		break;
	case SND_PCM_FORMAT_S16_LE:
		besbt->format = SND_PCM_FORMAT_S16_LE;
		break;
	case SND_PCM_FORMAT_S16_BE:
		besbt->format = SND_PCM_FORMAT_S16_BE;
		break;
	default:
		fprintf(stderr, "*** besbt: unsupported format %s\n", snd_pcm_format_name(io->format));
		return -EINVAL;
	}
	period_bytes = io->period_size * besbt->frame_bytes;
	besbt->period_shift = 0;
	for (i = 31; i >= 4; i--) {
		if (period_bytes & (1U << i)) {
			besbt->period_shift = i;
			break;
		}
	}
	if (! besbt->period_shift) {
		fprintf(stderr, "*** besbt: invalid period size %d\n", (int)io->period_size);
		return -EINVAL;
	}
	besbt->periods = io->buffer_size / io->period_size;

 _retry:
	tmp = besbt->period_shift | (besbt->periods << 16);
	if (ioctl(besbt->fd, AUDIOIOC_HWRESET, &tmp) < 0) {
		if (! besbt->fragment_set) {
			perror("SNDCTL_DSP_SETFRAGMENT");
			fprintf(stderr, "*** period shift = %d, periods = %d\n", besbt->period_shift, besbt->periods);
			return -EINVAL;
		}
		/* besbt has no proper way to reinitialize the fragments */
		/* try to reopen the device */
		close(besbt->fd);
		besbt->fd = open(besbt->device, io->stream == SND_PCM_STREAM_PLAYBACK ?
			       O_WRONLY : O_RDONLY);
		if (besbt->fd < 0) {
			err = -errno;
			SNDERR("Cannot reopen the device %s", besbt->device);
			return err;
		}
		io->poll_fd = besbt->fd;
		io->poll_events = io->stream == SND_PCM_STREAM_PLAYBACK ?
			POLLOUT : POLLIN;
		snd_pcm_ioplug_reinit_status(io);
		besbt->fragment_set = 0;
		goto _retry;
	}
	besbt->fragment_set = 1;

	if ((flags = fcntl(besbt->fd, F_GETFL)) < 0) {
		err = -errno;
		perror("F_GETFL");
	} else {
		oflags = flags;
		if (io->nonblock)
			flags |= O_NONBLOCK;
		else
			flags &= ~O_NONBLOCK;
		if (flags != oflags &&
		    fcntl(besbt->fd, F_SETFL, flags) < 0) {
			err = -errno;
			perror("F_SETFL");
		}
	}

	return 0;
}

#define ARRAY_SIZE(ary)	(sizeof(ary)/sizeof(ary[0]))

static int besbt_hw_constraint(snd_pcm_besbt_t *besbt)
{
    SNDERR("DEBUG !!");

#if 0
	snd_pcm_ioplug_t *io = &besbt->io; 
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

	/* check trigger */
	besbt->caps = 0;
	if (ioctl(besbt->fd, SNDCTL_DSP_GETCAPS, &besbt->caps) >= 0) {
		if (! (besbt->caps & DSP_CAP_TRIGGER))
			fprintf(stderr, "*** besbt: trigger is not supported!\n");
	}

	/* access type - interleaved only */
	if ((err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_ACCESS,
						 ARRAY_SIZE(access_list), access_list)) < 0)
		return err;

	/* supported formats */
	tmp = 0;
	ioctl(besbt->fd, SNDCTL_DSP_GETFMTS, &tmp);
	nformats = 0;
	if (tmp & AFMT_U8)
		format[nformats++] = SND_PCM_FORMAT_U8;
	if (tmp & AFMT_S16_LE)
		format[nformats++] = SND_PCM_FORMAT_S16_LE;
	if (tmp & AFMT_S16_BE)
		format[nformats++] = SND_PCM_FORMAT_S16_BE;
	if (tmp & AFMT_MU_LAW)
		format[nformats++] = SND_PCM_FORMAT_MU_LAW;
	if (! nformats)
		format[nformats++] = SND_PCM_FORMAT_S16;
	if ((err = snd_pcm_ioplug_set_param_list(io, SND_PCM_IOPLUG_HW_FORMAT,
						 nformats, format)) < 0)
		return err;
	
	/* supported channels */
	nchannels = 0;
	for (i = 0; i < 6; i++) {
		tmp = i + 1;
		if (ioctl(besbt->fd, SNDCTL_DSP_CHANNELS, &tmp) >= 0)
			channel[nchannels++] = tmp;
	}
	if (! nchannels) /* assume 2ch stereo */
		err = snd_pcm_ioplug_set_param_minmax(io, SND_PCM_IOPLUG_HW_CHANNELS,
						      2, 2);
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


static int besbt_close(snd_pcm_ioplug_t *io)
{
    SNDERR("DEBUG !!");

	snd_pcm_besbt_t *besbt = io->private_data;

	close(besbt->fd);
	free(besbt->device);
	free(besbt);
	return 0;
}

static const snd_pcm_ioplug_callback_t besbt_playback_callback = {
	.start = besbt_start,
	.stop = besbt_stop,
	.transfer = besbt_write,
	.pointer = besbt_pointer,
	.close = besbt_close,
	.hw_params = besbt_hw_params,
	.prepare = besbt_prepare,
	.drain = besbt_drain,
};

static const snd_pcm_ioplug_callback_t besbt_capture_callback = {
	.start = besbt_start,
	.stop = besbt_stop,
	.transfer = besbt_read,
	.pointer = besbt_pointer,
	.close = besbt_close,
	.hw_params = besbt_hw_params,
	.prepare = besbt_prepare,
	.drain = besbt_drain,
};


SND_PCM_PLUGIN_DEFINE_FUNC(besbt)
{
    SNDERR("DEBUG !!");

	snd_config_iterator_t i, next;
	const char *device = "/dev/pcm0";
	int err;
	snd_pcm_besbt_t *besbt;
	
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

	besbt = calloc(1, sizeof(*besbt));
	if (! besbt) {
		SNDERR("cannot allocate");
		return -ENOMEM;
	}

	besbt->device = strdup(device);
	if (besbt->device == NULL) {
		SNDERR("cannot allocate");
		free(besbt);
		return -ENOMEM;
	}
	besbt->fd = open(device, stream == SND_PCM_STREAM_PLAYBACK ?
		       O_WRONLY : O_RDONLY);
	if (besbt->fd < 0) {
		err = -errno;
		SNDERR("Cannot open device %s", device);
		goto error;
	}

	besbt->io.version = SND_PCM_IOPLUG_VERSION;
	besbt->io.name = "ALSA <-> BES PCM I/O Plugin";
	besbt->io.poll_fd = besbt->fd;
	besbt->io.poll_events = stream == SND_PCM_STREAM_PLAYBACK ? POLLOUT : POLLIN;
	besbt->io.mmap_rw = 0;
	besbt->io.callback = stream == SND_PCM_STREAM_PLAYBACK ?
		&besbt_playback_callback : &besbt_capture_callback;
	besbt->io.private_data = besbt;

	err = snd_pcm_ioplug_create(&besbt->io, name, stream, mode);
	if (err < 0)
		goto error;

	if ((err = besbt_hw_constraint(besbt)) < 0) {
		snd_pcm_ioplug_delete(&besbt->io);
		return err;
	}

	*pcmp = besbt->io.pcm;
	return 0;

 error:
	if (besbt->fd >= 0)
		close(besbt->fd);
	free(besbt->device);
	free(besbt);
	return err;
}

SND_PCM_PLUGIN_SYMBOL(besbt);
