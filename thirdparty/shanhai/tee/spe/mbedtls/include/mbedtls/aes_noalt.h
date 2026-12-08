/**
* @if copyright_display
 *      Copyright (C), 2018-2019, Arm Technology (China) Co., Ltd.
 *      All rights reserved
 *
 *      The content of this file or document is CONFIDENTIAL and PROPRIETARY
 *      to Arm Technology (China) Co., Ltd. It is subject to the terms of a
 *      License Agreement between Licensee and Arm Technology (China) Co., Ltd
 *      restricting among other things, the use, reproduction, distribution
 *      and transfer.  Each of the embodiments, including this information and
 *      any derivative work shall retain this copyright notice.
* @endif
 */

#ifndef _AES_NOALT_H_
#define _AES_NOALT_H_

#define MBEDTLS_ERR_AES_FUNCTION_NOT_SUPPORT         -0x0031

#define MBEDTLS_AES_DERIVED_MODEL_KEY       0
#define MBEDTLS_AES_DERIVED_DEVICE_ROOT_KEY 1

int mbedtls_aes_set_derived_key( mbedtls_aes_context *ctx,
                          int key_type,
                          int mode,
                          const unsigned char *ek1,
                          const unsigned char *ek2,
                          const unsigned char *ek3,
                          unsigned int ek1bits );

#endif