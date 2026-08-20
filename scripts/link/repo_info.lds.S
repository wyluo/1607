/***************************************************************************
 *
 * Copyright 2023-2024 BES.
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

#ifdef REPO_USED

	.repo_delimiter0 (.) : AT (FLASH_NC_TO_C(ADDR(.repo_delimiter0)))
	{
		LONG(0);
		. = ALIGN(4);
	} > FLASH_NC = 0x00000000

	.repo_manifest (.) : AT (FLASH_NC_TO_C(ADDR(.repo_manifest)))
	{
		KEEP(*(.repo_manifest))
		. = ALIGN(4);
	} > FLASH_NC = 0x00000000

	.repo_delimiter1 (.) : AT (FLASH_NC_TO_C(ADDR(.repo_delimiter1)))
	{
		LONG(0);
		. = ALIGN(4);
	} > FLASH_NC = 0x00000000

	.repo_revison (.) : AT (FLASH_NC_TO_C(ADDR(.repo_revison)))
	{
		KEEP(*(.repo_revision))
		. = ALIGN(4);
	} > FLASH_NC = 0x00000000

	.repo_delimiter2 (.) : AT (FLASH_NC_TO_C(ADDR(.repo_delimiter2)))
	{
		LONG(0);
		. = ALIGN(4);
	} > FLASH_NC = 0x00000000

#endif
