/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#ifndef __COMPORT_H__
#define __COMPORT_H__

typedef struct ComPort_st {
    HANDLE comHandle;
    DWORD comBaudRate;
    BYTE comByteSize;
    BYTE comParity;
    BYTE comStopBits;
} COMPORT_T, *COMPORT;

COMPORT ComPort_openComPort(LPCTSTR comName, DWORD comBaudRate);
COMPORT ComPort_closeComPort(COMPORT comPort);
DWORD ComPort_readData(COMPORT comPort, LPVOID comRxData, DWORD comRxBytes);
BOOL ComPort_writeData(COMPORT comPort, LPVOID comTxData, DWORD comTxBytes);
VOID ComPort_setDCB(COMPORT comPort);

#endif	/* __COMPORT_H__ */
