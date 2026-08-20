/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.13         v1.0
 *
 ****************************************************************************/
#include "CppObject.h"

#include "heap_api.h"

void* CppObject::_hd = nullptr;

void* CppObject::operator new(unsigned size)
{
    return heap_malloc((heap_handle_t)_hd, size);
}

void CppObject::operator delete(void* ptr)
{
    return heap_free((heap_handle_t)_hd, (int*)ptr);
}

void CppObject::register_pool_buffer(void* buff, int size)
{
    _hd = heap_register(buff, size);
}
