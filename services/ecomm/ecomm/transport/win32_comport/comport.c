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

#if defined(ECOMM_TRANSPORT_WIN32_COMPORT)

#include <windows.h>

#include "comport.h"

#define COM_RX_BUF_SIZE         8192
#define COM_TX_BUF_SIZE         8192

static VOID ComPort_setTimeouts(COMPORT comPort);

COMPORT ComPort_openComPort(LPCTSTR comName, DWORD comBaudRate)
{
    COMPORT comPort;
    BOOL retval;

    comPort = (COMPORT)malloc(sizeof(COMPORT_T));
    if (comPort == NULL) {
        return NULL;
    }
    ZeroMemory(comPort, sizeof(COMPORT_T));

    comPort->comHandle = CreateFile(
        comName,
        GENERIC_READ | GENERIC_WRITE,
        0,
        0,
        OPEN_EXISTING,
        0,
        0
    );
    if (comPort->comHandle == INVALID_HANDLE_VALUE) {
        free(comPort);
        return NULL;
    }

    comPort->comBaudRate = comBaudRate;
    comPort->comByteSize = 8;
    comPort->comParity = NOPARITY;
    comPort->comStopBits = ONESTOPBIT;

    retval = SetupComm(
        comPort->comHandle,
        COM_RX_BUF_SIZE,
        COM_TX_BUF_SIZE
    );
    if (retval == FALSE) {
        ComPort_closeComPort(comPort);
        return NULL;
    }

    retval = PurgeComm(
        comPort->comHandle,
        PURGE_TXABORT | PURGE_RXABORT | PURGE_TXCLEAR | PURGE_RXCLEAR
    );
    if (retval == FALSE) {
        ComPort_closeComPort(comPort);
        return NULL;
    }
    ComPort_setDCB(comPort);

    ComPort_setTimeouts(comPort);

    return comPort;
}


COMPORT ComPort_closeComPort(COMPORT comPort)
{
    if (comPort->comHandle != INVALID_HANDLE_VALUE) {
        CloseHandle(comPort->comHandle);
        free(comPort);
        comPort = NULL;
    }

    return comPort;
}


DWORD ComPort_readData(COMPORT comPort, LPVOID comRxData, DWORD comRxBytes)
{
    DWORD comErrors;
    COMSTAT comStat;
    DWORD comReadBytes;

    comReadBytes = 0;

    if (comPort->comHandle != INVALID_HANDLE_VALUE) {
        ClearCommError(comPort->comHandle, &comErrors, &comStat);
        ReadFile(comPort->comHandle, comRxData, comRxBytes, &comReadBytes, NULL);
    }

    return comReadBytes;
}


BOOL ComPort_writeData(COMPORT comPort, LPVOID comTxData, DWORD comTxBytes)
{
    DWORD comErrors;
    COMSTAT comStat;
    DWORD comWrittenBytes;
    BOOL retval;
    BOOL result;

    result = TRUE;
    comWrittenBytes = 0;

    if (comPort->comHandle != INVALID_HANDLE_VALUE) {
        ClearCommError(comPort->comHandle, &comErrors, &comStat);
        retval = WriteFile(comPort->comHandle, comTxData, comTxBytes, &comWrittenBytes, NULL);
        if ((retval == FALSE) || (comWrittenBytes != comTxBytes)) {
            result = FALSE;
        }
    }
    else {
        result = FALSE;
    }

    return result;
}


void ComPort_setDCB(COMPORT comPort)
{
    DCB comDCB;

    if (comPort->comHandle != INVALID_HANDLE_VALUE) {

        GetCommState(comPort->comHandle, &comDCB);

        comDCB.BaudRate = comPort->comBaudRate;
        comDCB.ByteSize = comPort->comByteSize;
        comDCB.Parity = comPort->comParity;
        comDCB.StopBits = comPort->comStopBits;

        comDCB.fBinary = TRUE;
        if (comPort->comParity == NOPARITY) {
            comDCB.fParity = FALSE;
        }
        else {
            comDCB.fParity = TRUE;
        }
        comDCB.fOutxCtsFlow = FALSE;
        comDCB.fOutxDsrFlow = FALSE;
        comDCB.fDtrControl = DTR_CONTROL_DISABLE;
        comDCB.fDsrSensitivity = FALSE;
        comDCB.fRtsControl = RTS_CONTROL_DISABLE;
        comDCB.fAbortOnError = TRUE;


        SetCommState(comPort->comHandle, &comDCB);
    }

    return;
}


static void ComPort_setTimeouts(COMPORT comPort)
{
    COMMTIMEOUTS comTimeouts;

    if (comPort->comHandle != INVALID_HANDLE_VALUE) {

        GetCommTimeouts(comPort->comHandle, &comTimeouts);

        comTimeouts.ReadIntervalTimeout = 0;
        comTimeouts.ReadTotalTimeoutMultiplier = 0;
        comTimeouts.ReadTotalTimeoutConstant = 10;
        comTimeouts.WriteTotalTimeoutMultiplier = 0;
        comTimeouts.WriteTotalTimeoutConstant = 0;

        SetCommTimeouts(comPort->comHandle, &comTimeouts);
    }

    return;
}

#endif /* ECOMM_TRANSPORT_WIN32_COMPORT */
