/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#include <errno.h>
#include <reent.h>
#include <sys/unistd.h>
#include "hal_trace.h"

/* On this platform printf() reaches _write_r() provided by libgloss, which
 * forwards each byte to outbyte() in libminrt. That outbyte() only stores the
 * data into an internal memory buffer and never emits it anywhere. Define
 * _write_r() here so it overrides the libgloss version and redirects
 * stdout/stderr to the TRACE channel.
 */
_READ_WRITE_RETURN_TYPE _write_r(struct _reent *ptr, int fd,
                                const void *buf, size_t nbyte)
{
    if (fd != STDOUT_FILENO && fd != STDERR_FILENO) {
        ptr->_errno = EBADF;
        return -1;
    }

    if (nbyte == 0) {
        return 0;
    }

    hal_trace_output((const unsigned char *)buf, (unsigned int)nbyte);

    return (_READ_WRITE_RETURN_TYPE)nbyte;
}
