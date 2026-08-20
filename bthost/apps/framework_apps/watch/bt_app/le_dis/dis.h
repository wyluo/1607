/****************************************************************************
 *  Copyright (C) 2025  BES Corporation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ***************************************************************************/

#ifndef __DIS_H__
#define __DIS_H__

#include <stdint.h>
#include <stdbool.h>
#include <bt.h>

//for Device info service all char only can be read

#define DIS_SERVICE_UUID        0x180A

#define DIS_CHAR_MANU_NAME_UUID     0x2A29

#define DIS_CHAR_MODEL_NUM_UUID     0x2A24

#define DIS_CHAR_SERIAL_NUM_UUID     0x2A25

#define DIS_CHAR_HW_REVISION_UUID     0x2A27

#define DIS_CHAR_FW_REVISION_UUID     0x2A26

#define DIS_CHAR_SW_REVISION_UUID     0x2A28

#define DIS_CHAR_SYSTEM_ID_UUID     0x2A23

#define DIS_CHAR_IEEE_REG_DATA_LIST_UUID     0x2A2A

#define DIS_CHAR_PNP_ID_UUID     0x2A50

#define DIS_CHAR_UDI_FOR_MRDICAL_DEVICE_UUID     0x2BFF

#define DIS_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS

#endif //__BATT_H__
