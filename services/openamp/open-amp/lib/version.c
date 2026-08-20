/*
 * Copyright (c) 2021, STMicroelectronics
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#define OPENAMP_VERSION_MAJOR 1
#define OPENAMP_VERSION_MINOR 3
#define OPENAMP_VERSION_PATCH 0

#define OPENAMP_VERSION "1.3.0"

int openamp_version_major(void)
{
	return OPENAMP_VERSION_MAJOR;
}

int openamp_version_minor(void)
{
	return OPENAMP_VERSION_MINOR;
}

int openamp_version_patch(void)
{
	return OPENAMP_VERSION_PATCH;
}

const char *openamp_version(void)
{
	return OPENAMP_VERSION;
}
