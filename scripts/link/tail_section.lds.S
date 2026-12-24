/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifdef FLASH_DUAL_CHIP
#if (FLASH_DUAL_CHIP & (1 << 0))
#define FLASH0_SECTION_ALIGN				8K
#else
#define FLASH0_SECTION_ALIGN				4K
#endif
#ifdef USE_MULTI_FLASH
#if (FLASH_DUAL_CHIP & (1 << 1))
#define FLASH1_SECTION_ALIGN				8K
#else
#define FLASH1_SECTION_ALIGN				4K
#endif
#endif
#else
#define FLASH0_SECTION_ALIGN				4K
#ifdef USE_MULTI_FLASH
#define FLASH1_SECTION_ALIGN				4K
#endif
#endif

#define PROMPT_SECTION_LOC					0
#define AUD_SECTION_LOC						0
#define FACTORY_SECTION_LOC					0

#ifdef USE_MULTI_FLASH
#ifndef NORFLASH_FS_ADDR
#define FLASH_FS_SECTION_LOC				1
#endif
#define FLASH1_CALIB_SECTION_LOC			1
#define COMBO_SECTION_LOC					1
#define HOTWORD_SECTION_LOC					1
#define RAM_DUMP_SECTION_LOC				1
#define BT_CONTROLLER_RAM_DUMP_SECTION_LOC	1
#define CORE_DUMP_SECTION_LOC				1
#define OTA_UPGRADE_SECTION_LOC				1
#define LOG_DUMP_SECTION_LOC				1
#define CRASH_DUMP_SECTION_LOC				1
#define CUSTOM_PARAMETER_SECTION_LOC		1
#define LHDC_LICENSE_SECTION_LOC			1
#define USERDATA_SECTION_LOC				1
#define RESERVED_SECTION_LOC				1
#define WIFI_USERDATA_SECTION_LOC			1
#define FINDMY_INFO_SECTION_LOC             1
#else
#ifndef NORFLASH_FS_ADDR
#define FLASH_FS_SECTION_LOC				0
#endif
#define COMBO_SECTION_LOC					0
#define HOTWORD_SECTION_LOC					0
#define RAM_DUMP_SECTION_LOC				0
#define BT_CONTROLLER_RAM_DUMP_SECTION_LOC	0
#define CORE_DUMP_SECTION_LOC				0
#define OTA_UPGRADE_SECTION_LOC				0
#define LOG_DUMP_SECTION_LOC				0
#define CRASH_DUMP_SECTION_LOC				0
#define CUSTOM_PARAMETER_SECTION_LOC		0
#define LHDC_LICENSE_SECTION_LOC			0
#define USERDATA_SECTION_LOC				0
#define RESERVED_SECTION_LOC				0
#define WIFI_USERDATA_SECTION_LOC			0
#define FINDMY_INFO_SECTION_LOC             0
#endif

#ifdef USE_MULTI_FLASH
#define FLASH0_NC							FLASH_NC
#define FLASH_LOC(s)						CONCAT_NAME(CONCAT_NAME(FLASH, CONCAT_NAME(s, _SECTION_LOC)), _NC)
#define SECTION_ALIGN(s)					CONCAT_NAME(CONCAT_NAME(FLASH, CONCAT_NAME(s, _SECTION_LOC)), _SECTION_ALIGN)
#define SECTION_SIZE_LOC(n, s)				((n == CONCAT_NAME(s, _SECTION_LOC)) ? SECTION_SIZE(s) : 0)
#else
#define FLASH_LOC(s)						FLASH_NC
#define SECTION_ALIGN(s)					FLASH0_SECTION_ALIGN
#define SECTION_SIZE_LOC(n, s)				SECTION_SIZE(s)
#endif
#define SECTION_SIZE(s)						((CONCAT_NAME(s, _SECTION_SIZE) + SECTION_ALIGN(s) - 1) & ~(SECTION_ALIGN(s) - 1))

	/* XZX_CODE: xzx_user_data (main + backup) and xzx_factory_data, in front of all other tail sections */
#ifdef XZX_USER_DATA_SECTION_SIZE
#define XZX_USER_DATA_SECTION_LOC			0
#define XZX_FACTORY_DATA_SECTION_LOC		0
#define XZX_SECTIONS_SIZE					(SECTION_SIZE(XZX_USER_DATA) * 2 + SECTION_SIZE(XZX_FACTORY_DATA))
#else
#define XZX_SECTIONS_SIZE					0
#endif

	__flash_tail_sec_start = ORIGIN(FLASH_NC) + LENGTH(FLASH_NC) -
							XZX_SECTIONS_SIZE -
							SECTION_SIZE_LOC(0, FACTORY) -
							SECTION_SIZE_LOC(0, RESERVED) -
							SECTION_SIZE_LOC(0, AUD) -
							SECTION_SIZE_LOC(0, USERDATA) * 2 -
							SECTION_SIZE_LOC(0, WIFI_USERDATA) * 2 -
							SECTION_SIZE_LOC(0, CUSTOM_PARAMETER) -
							SECTION_SIZE_LOC(0, LHDC_LICENSE) -
							SECTION_SIZE_LOC(0, CRASH_DUMP) -
							SECTION_SIZE_LOC(0, LOG_DUMP) -
							SECTION_SIZE_LOC(0, OTA_UPGRADE) -
							SECTION_SIZE_LOC(0, CORE_DUMP) -
							SECTION_SIZE_LOC(0, BT_CONTROLLER_RAM_DUMP) -
							SECTION_SIZE_LOC(0, RAM_DUMP) -
							SECTION_SIZE_LOC(0, HOTWORD) -
							SECTION_SIZE_LOC(0, PROMPT) -
							SECTION_SIZE_LOC(0, COMBO) -
							SECTION_SIZE_LOC(0, FINDMY_INFO) -
#ifndef NORFLASH_FS_ADDR
							SECTION_SIZE_LOC(0, FLASH_FS) -
#endif
							0;

	.dummy_flash_tail (__flash_tail_sec_start - 16) (NOLOAD) : AT (ADDR(.dummy_flash_tail))
	{
		__dummy_flash_tail_start = .;
 		. = ALIGN(FLASH0_SECTION_ALIGN);
		__dummy_flash_tail_end = .;
	} > FLASH_NC
	ASSERT(__flash_tail_sec_start == __dummy_flash_tail_end, "Bad dummy_flash_tail")

#ifdef USE_MULTI_FLASH
	__flash1_tail_sec_start = ORIGIN(FLASH1_NC) + LENGTH(FLASH1_NC) -
							SECTION_SIZE_LOC(1, FACTORY) -
							SECTION_SIZE_LOC(1, RESERVED) -
							SECTION_SIZE_LOC(1, AUD) -
							SECTION_SIZE_LOC(1, USERDATA) * 2 -
							SECTION_SIZE_LOC(1, WIFI_USERDATA) * 2 -
							SECTION_SIZE_LOC(1, CUSTOM_PARAMETER) -
							SECTION_SIZE_LOC(1, LHDC_LICENSE) -
							SECTION_SIZE_LOC(1, CRASH_DUMP) -
							SECTION_SIZE_LOC(1, LOG_DUMP) -
							SECTION_SIZE_LOC(1, OTA_UPGRADE) -
							SECTION_SIZE_LOC(1, CORE_DUMP) -
							SECTION_SIZE_LOC(1, BT_CONTROLLER_RAM_DUMP) -
							SECTION_SIZE_LOC(1, RAM_DUMP) -
							SECTION_SIZE_LOC(1, HOTWORD) -
							SECTION_SIZE_LOC(1, PROMPT) -
							SECTION_SIZE_LOC(1, COMBO) -
							SECTION_SIZE_LOC(1, FLASH1_CALIB) -
							SECTION_SIZE_LOC(1, FINDMY_INFO) -
#ifndef NORFLASH_FS_ADDR
							SECTION_SIZE_LOC(1, FLASH_FS) -
#endif
							0;


	.dummy_flash1_tail (__flash1_tail_sec_start - 16) (NOLOAD) :
	{
		__dummy_flash1_tail_start = .;
		. = ALIGN(FLASH1_SECTION_ALIGN);
		__dummy_flash1_tail_end = .;
	} > FLASH1_NC
	ASSERT(__flash1_tail_sec_start == __dummy_flash1_tail_end, "Bad dummy_flash1_tail")
#endif

#ifdef XZX_USER_DATA_SECTION_SIZE
	.xzx_user_data (NOLOAD) :
	{
		__xzx_user_data_start = .;
		. = SECTION_SIZE(XZX_USER_DATA) * 2;
		__xzx_user_data_end = .;
	} > FLASH_LOC(XZX_USER_DATA)

	.xzx_factory_data (NOLOAD) :
	{
		__xzx_factory_data_start = .;
		. = SECTION_SIZE(XZX_FACTORY_DATA);
		__xzx_factory_data_end = .;
	} > FLASH_LOC(XZX_FACTORY_DATA)
#endif

#ifndef NORFLASH_FS_ADDR
	.flash_fs (NOLOAD):
	{
		__flash_fs_start = .;
		. = SECTION_SIZE(FLASH_FS);
		__flash_fs_end = .;
	} > FLASH_LOC(FLASH_FS)
#endif
#ifdef FLASH1_CALIB_SECTION_SIZE
    .flash1_calib (NOLOAD):
	{
		__flash1_calib_start = .;
		. = SECTION_SIZE(FLASH1_CALIB);
		__flash1_calib_end = .;
	} > FLASH_LOC(FLASH1_CALIB)
#endif

	.combo (NOLOAD):
	{
		__combo_start = .;
		. = SECTION_SIZE(COMBO);
		__combo_end = .;
	} > FLASH_LOC(COMBO)

	.prompt (NOLOAD):
	{
		__prompt_start = .;
		. = SECTION_SIZE(PROMPT);
		__prompt_end = .;
	} > FLASH_LOC(PROMPT)

#if defined(GSOUND_HOTWORD_EXTERNAL) && !defined(MODEL_FILE_EMBEDED)
	.hotword_model (NOLOAD):
	{
		__hotword_model_start = .;
		. = SECTION_SIZE(HOTWORD);
		__hotword_model_end = .;
	} > FLASH_LOC(HOTWORD)
#endif

	.findmy_info_section (NOLOAD):
	{
		__findmy_info_start = .;
		. = SECTION_SIZE(FINDMY_INFO);
		__findmy_info_end = .;
	} > FLASH_LOC(FINDMY_INFO)

	.ramdump_section (NOLOAD) :
	{
		__ramdump_section_start = .;
		. = SECTION_SIZE(RAM_DUMP);
		__ramdump_section_end = .;
	} > FLASH_LOC(RAM_DUMP)

	.bt_controller_ramdump_section (NOLOAD) :
	{
		__bt_controller_ramdump_section_start = .;
		. = SECTION_SIZE(BT_CONTROLLER_RAM_DUMP);
		__bt_controller_ramdump_section_end = .;
	} > FLASH_LOC(BT_CONTROLLER_RAM_DUMP)

	.coredump_section (NOLOAD) :
	{
		__coredump_section_start = .;
		. = SECTION_SIZE(CORE_DUMP);
		__coredump_section_end = .;
	} > FLASH_LOC(CORE_DUMP)

	.ota_upgrade_log (NOLOAD) :
	{
		__ota_upgrade_log_start = .;
		. = SECTION_SIZE(OTA_UPGRADE);
		__ota_upgrade_log_end = .;
	} > FLASH_LOC(OTA_UPGRADE)

	.log_dump (NOLOAD) :
	{
		__log_dump_start = .;
		. = SECTION_SIZE(LOG_DUMP);
		__log_dump_end = .;
	} > FLASH_LOC(LOG_DUMP)

	.crash_dump (NOLOAD) :
	{
		__crash_dump_start = .;
		. = SECTION_SIZE(CRASH_DUMP);
		__crash_dump_end = .;
	} > FLASH_LOC(CRASH_DUMP)

	.custom_parameter (NOLOAD) :
	{
		__custom_parameter_start = .;
		. = SECTION_SIZE(CUSTOM_PARAMETER);
		__custom_parameter_end = .;
	} > FLASH_LOC(CUSTOM_PARAMETER)

	.lhdc_license (NOLOAD) :
	{
		__lhdc_license_start = .;
		. = SECTION_SIZE(LHDC_LICENSE);
		__lhdc_license_end = .;
	} > FLASH_LOC(LHDC_LICENSE)

	.wifi_userdata (NOLOAD) :
	{
		__wifi_userdata_start = .;
		. = SECTION_SIZE(WIFI_USERDATA) * 2;
		__wifi_userdata_end = .;
	} > FLASH_LOC(WIFI_USERDATA)

	.userdata (NOLOAD) :
	{
		__userdata_start = .;
		. = SECTION_SIZE(USERDATA) * 2;
		__userdata_end = .;
	} > FLASH_LOC(USERDATA)

	.audio (NOLOAD) :
	{
		__aud_start = .;
		. = SECTION_SIZE(AUD);
		__aud_end = .;
	} > FLASH_LOC(AUD)

	.reserved (NOLOAD) :
	{
		__reserved_start = .;
		. = SECTION_SIZE(RESERVED);
		__reserved_end = .;
	} > FLASH_LOC(RESERVED)

	.factory (NOLOAD) :
	{
		__factory_start = .;
		. = SECTION_SIZE(FACTORY);
		__factory_end = .;
	} > FLASH_LOC(FACTORY)
