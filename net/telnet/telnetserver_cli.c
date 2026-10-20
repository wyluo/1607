/*
 * Copyright 2013 Tenkiv, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may not use this file except in compliance with
 * the License. You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software distributed under the License is distributed on
 * an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the License for the
 * specific language governing permissions and limitations under the License.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "telnetserver.h"
#include "hal_trace.h"
#include "sys.h"
#include "sys_arch.h"
#include "eshell.h"

#define MAX_COMMANDLINE_LENGTH 512U
#define TELNET_OUTBUF_SIZE 512

static uint32_t g_currentConsole;
static TelnetServer_t *telnetHandler = NULL;
extern int proc_onecmd(int argc, char *argv[]);
extern __WEAK int32_t cli_handle_input(char *inbuf);
void TelnetServerProcess(const void* arg);
osThreadDef(TelnetServerProcess, osPriorityNormal, 1, 1024*32, "telnetserver");

/**
 * Clear all characters from the command buffer.
 *
 * @param none
 * @retval none
 */
void ClearCommandBuffer(TelnetServer_t *telnetServer)
{
    for (int i = 0; i < MAX_COMMANDLINE_LENGTH; ++i) {
        telnetServer->interpreter.command_buffer[i] = '\0';
    }
    telnetServer->interpreter.buffer_position = 0U;
}

uint32_t TelnetGetConsoleIndex(void)
{
    return g_currentConsole;
}

void CommandAddChar(TelnetServer_t *telnetServer, const char character)
{
    if (character != 0x00 && telnetServer->interpreter.buffer_position < MAX_COMMANDLINE_LENGTH)
    {
        if (character == 0x0A || character == 0x0D) {
            /* We have reached the end of a command, parse it */
            TRACE(2, "%s, line:%d, telnetServer = %p", __func__, __LINE__, telnetServer);
            telnetServer->interpreter.command_buffer[telnetServer->interpreter.buffer_position] = character; /* Add the character at the current position */
            ++telnetServer->interpreter.buffer_position; /* Move the buffer pointer to the next position */
#ifdef __USE_EXTERN_CONSOLE__
            telnetServer->interpreter.buffer_position--;
            telnetServer->interpreter.command_buffer[telnetServer->interpreter.buffer_position] = '\0'; /* Add the character at the current position */
            cli_handle_input(telnetServer->interpreter.command_buffer);
#else
            eshell_enqueue((uint8_t *)telnetServer->interpreter.command_buffer, telnetServer->interpreter.buffer_position);
#endif
            /* Clear the command buffer */
            ClearCommandBuffer(telnetServer);
        } else if (character == 0x08 || character == 0x7F) {
            /* Remove the last character from the buffer */
            if (telnetServer->interpreter.buffer_position > 0)
            {
                --telnetServer->interpreter.buffer_position; /* Move the list back one */
                telnetServer->interpreter.command_buffer[telnetServer->interpreter.buffer_position] = '\0'; /* Set the current position to a null character */
            }
        } else if (character == 0x20) {
           if (telnetServer->interpreter.buffer_position > 0
               && telnetServer->interpreter.command_buffer[telnetServer->interpreter.buffer_position - 1] != 0x20)
           {
               /* Add another character to the buffer */
               telnetServer->interpreter.command_buffer[telnetServer->interpreter.buffer_position] = character; /* Add the character at the current position */
               ++telnetServer->interpreter.buffer_position; /* Move the buffer pointer to the next position */
           }
           /* If the previous character is a space, ignore further spaces */
        } else {
            /* Add another character to the buffer */
            telnetServer->interpreter.command_buffer[telnetServer->interpreter.buffer_position] = character; /* Add the character at the current position */
            ++telnetServer->interpreter.buffer_position; /* Move the buffer pointer to the next position */
        }
    }
    return;
}

void TelnetServerProcess(const void* arg)
{
    if (InitializeTelnetServer() != TELNET_OK) {
        return;
    }
    while (1) {
        osDelay(1000);
        TRACE(0, "%s: error", __func__);
    }
}

void TelnetRedirectPritHanlder(TelnetServer_t *handler, unsigned int index)
{
    telnetHandler = handler;
    g_currentConsole = index;
}

int TelnetPrintfHook(const unsigned char* data, unsigned int size)
{
    int ret = 0;

    if (telnetHandler) {
        ret = TelnetWriteString(telnetHandler, (const char *)data, size);
    }
    return ret;
}

int TelnetWriteDefault(void* hanlder, const char *string, int len)
{
    return TelnetWriteString((TelnetServer_t *)hanlder, string, len);
}

int32_t telnet_printf(TelnetServer_t *telnetServer, const char *buffer, ...)
{
    va_list ap;
    int32_t sz, len;
    char *pos     = NULL;
    char *message = NULL;

    message = (char *)malloc(TELNET_OUTBUF_SIZE);
    if (message == NULL) {
        return -1;
    }
    memset(message, 0, TELNET_OUTBUF_SIZE);
    sz = 0;
    pos = message + sz;
    va_start(ap, buffer);
    len = vsnprintf(pos, TELNET_OUTBUF_SIZE - sz, buffer, ap);
    va_end(ap);
    if (len <= 0) {
        free(message);
        return 0;
    }
    if (telnetServer) {
        TelnetWriteString(telnetServer, message, len);
    }
    free(message);
    return 0;
}

void telnetserver_start(void)
{
    TRACE(0, "%s: start", __func__);
    sys_thread_new("TelnetServerProcess", TelnetServerProcess, NULL, 1024 * 128, osPriorityNormal);
    hal_trace_app_register(HAL_TRACE_APP_REG_ID_0, NULL, TelnetPrintfHook);
}