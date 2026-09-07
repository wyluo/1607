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
#include <alsa/control_external.h>
#include "nuttx/audio/audio.h"

#define SOUND_MIXER_NRDEVICES 4

typedef struct snd_ctl_besnuttx {
	snd_ctl_ext_t ext;
	char *device;
	int fd;
	int exclusive_input;
	int stereo_mask;
	unsigned int num_vol_ctls;
} snd_ctl_besnuttx_t;

static const char *const vol_devices[SOUND_MIXER_NRDEVICES] = {
	[0] =	"Playback Volume",
	[1] =	"Mic Volume",
	[2] =	"Playback Switch",
	[3] =	"Mic Switch",
};


static void besnuttx_close(snd_ctl_ext_t *ext)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
    SNDERR("DEBUG !!");

	close(besnuttx->fd);
	free(besnuttx->device);
	free(besnuttx);
}

static int besnuttx_elem_count(snd_ctl_ext_t *ext)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
	int num;
    SNDERR("DEBUG !!");

	num = besnuttx->num_vol_ctls;
	return num;
}

static int besnuttx_elem_list(snd_ctl_ext_t *ext, unsigned int offset, snd_ctl_elem_id_t *id)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
    SNDERR("DEBUG !!");

	snd_ctl_elem_id_set_interface(id, SND_CTL_ELEM_IFACE_MIXER);
	if (offset < besnuttx->num_vol_ctls)
		snd_ctl_elem_id_set_name(id, vol_devices[offset]);
	else {
		offset -= besnuttx->num_vol_ctls;
		snd_ctl_elem_id_set_name(id, vol_devices[offset]);
	}
	return 0;
}

#define OSS_KEY_DEVICE_MASK	0x1f
#define OSS_KEY_CAPTURE_FLAG	(1 << 8)
#define OSS_KEY_CAPTURE_MUX	(1 << 16)

static snd_ctl_ext_key_t besnuttx_find_elem(snd_ctl_ext_t *ext,
				       const snd_ctl_elem_id_t *id)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
	const char *name;
	unsigned int i, key, numid;

	numid = snd_ctl_elem_id_get_numid(id);
	name = snd_ctl_elem_id_get_name(id);
    SNDERR("numid:%d, name:%s", id,name);
	for (i = 0; i < besnuttx->num_vol_ctls; i++) {
		if (! strcmp(name, vol_devices[i]))
			return i;
	}
	return SND_CTL_EXT_KEY_NOT_FOUND;
}

static int besnuttx_get_attribute(snd_ctl_ext_t *ext, snd_ctl_ext_key_t key,
			     int *type, unsigned int *acc, unsigned int *count)
{
    SNDERR("DEBUG !!");

	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
	*type = SND_CTL_ELEM_TYPE_INTEGER;
	*acc = SND_CTL_EXT_ACCESS_READWRITE;
	*count = 1;
	return 0;
}

static int besnuttx_get_integer_info(snd_ctl_ext_t *ext ATTRIBUTE_UNUSED,
				snd_ctl_ext_key_t key ATTRIBUTE_UNUSED,
				long *imin, long *imax, long *istep)
{
    SNDERR("DEBUG !!");

	*istep = 0;
	*imin = 0;
	*imax = 100;
	return 0;
}

static int besnuttx_get_enumerated_info(snd_ctl_ext_t *ext,
				   snd_ctl_ext_key_t key ATTRIBUTE_UNUSED,
				   unsigned int *items)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
    SNDERR("DEBUG !!");

	*items = 0;
	return 0;
}

static int besnuttx_get_enumerated_name(snd_ctl_ext_t *ext,
				   snd_ctl_ext_key_t key ATTRIBUTE_UNUSED,
				   unsigned int item, char *name,
				   size_t name_max_len)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
    SNDERR("DEBUG !!");

	if (item >= besnuttx->num_vol_ctls)
		return -EINVAL;
	strncpy(name, vol_devices[item], name_max_len - 1);
	name[name_max_len - 1] = 0;
	return 0;
}

static int besnuttx_read_integer(snd_ctl_ext_t *ext, snd_ctl_ext_key_t key, long *value)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
	int val;
    SNDERR("DEBUG !!");
    *value = 0;
	return 0;
}

static int besnuttx_read_enumerated(snd_ctl_ext_t *ext,
			       snd_ctl_ext_key_t key ATTRIBUTE_UNUSED,
			       unsigned int *items)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
	unsigned int i, val;
    SNDERR("DEBUG !!");
	*items = 0;
	return 0;
}

static int besnuttx_write_integer(snd_ctl_ext_t *ext, snd_ctl_ext_key_t key, long *value)
{
	snd_ctl_besnuttx_t *besnuttx = ext->private_data;
	int val, oval;

    SNDERR("DEBUG key:%d,value:%d!!",key,*value);
}

static int besnuttx_write_enumerated(snd_ctl_ext_t *ext,
				snd_ctl_ext_key_t key ATTRIBUTE_UNUSED,
				unsigned int *items)
{
    SNDERR("DEBUG !!");
	return 1;
}

static int besnuttx_read_event(snd_ctl_ext_t *ext ATTRIBUTE_UNUSED,
			  snd_ctl_elem_id_t *id ATTRIBUTE_UNUSED,
			  unsigned int *event_mask ATTRIBUTE_UNUSED)
{
	return -EAGAIN;
}

static snd_ctl_ext_callback_t besnuttx_ext_callback = {
	.close = besnuttx_close,
	.elem_count = besnuttx_elem_count,
	.elem_list = besnuttx_elem_list,
	.find_elem = besnuttx_find_elem,
	.get_attribute = besnuttx_get_attribute,
	.get_integer_info = besnuttx_get_integer_info,
	.get_enumerated_info = besnuttx_get_enumerated_info,
	.get_enumerated_name = besnuttx_get_enumerated_name,
	.read_integer = besnuttx_read_integer,
	.read_enumerated = besnuttx_read_enumerated,
	.write_integer = besnuttx_write_integer,
	.write_enumerated = besnuttx_write_enumerated,
	.read_event = besnuttx_read_event,
};


SND_CTL_PLUGIN_DEFINE_FUNC(besnuttx)
{
	snd_config_iterator_t it, next;
	const char *device = "/dev/pcm0";
	int i, err, val;
	snd_ctl_besnuttx_t *besnuttx;
	
	snd_config_for_each(it, next, conf) {
		snd_config_t *n = snd_config_iterator_entry(it);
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
	besnuttx->device = strdup(device);
	besnuttx->fd = -1;
	if (besnuttx->device == NULL) {
		SNDERR("cannot allocate");
		free(besnuttx);
		return -ENOMEM;
	}
	besnuttx->fd = open(device, O_RDWR);
	if (besnuttx->fd < 0) {
		err = -errno;
		SNDERR("Cannot open device %s", device);
		goto error;
	}
	besnuttx->ext.version = SND_CTL_EXT_VERSION;
	besnuttx->ext.card_idx = 0; /* FIXME */
	strncpy(besnuttx->ext.id, "123456", sizeof(besnuttx->ext.id) - 1);
	strcpy(besnuttx->ext.driver, "BES Mixer");
	strncpy(besnuttx->ext.name, "BES Mixer", sizeof(besnuttx->ext.name) - 1);
	strncpy(besnuttx->ext.longname, "BES Mixer", sizeof(besnuttx->ext.longname) - 1);
	strncpy(besnuttx->ext.mixername, "BES Mixer", sizeof(besnuttx->ext.mixername) - 1);
	besnuttx->ext.poll_fd = -1;
	besnuttx->ext.callback = &besnuttx_ext_callback;
	besnuttx->ext.private_data = besnuttx;

	besnuttx->num_vol_ctls = 4;

	err = snd_ctl_ext_create(&besnuttx->ext, name, mode);
	if (err < 0)
		goto error;

	*handlep = besnuttx->ext.handle;
	return 0;

 error:
	if (besnuttx->fd >= 0)
		close(besnuttx->fd);
	free(besnuttx->device);
	free(besnuttx);
	return err;
}

SND_CTL_PLUGIN_SYMBOL(besnuttx);
