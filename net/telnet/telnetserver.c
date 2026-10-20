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

/*--------------------------------------------------------------------------------------------------------*/
/* INCLUDES */
/*--------------------------------------------------------------------------------------------------------*/
#include <stdio.h>
#include "lwip/debug.h"
#include "lwip/stats.h"
#include "lwip/tcp.h"
#include "hal_trace.h"
#include "sys.h"
#include "telnetserver.h"
#include "sockets.h"

#define TELNET_DEBUG
//#define TELNET_CHAR_DEBUG
/*--------------------------------------------------------------------------------------------------------*/
/* PRIVATE DEFINES */
/*--------------------------------------------------------------------------------------------------------*/
#define SIZE_TOSTRING_BUFFER 512U
#ifndef SOCK_SERVER_PORT
#define SOCK_SERVER_PORT  23U
#endif

#define ERROR_MESSAGE_HEADER "\n\r--------------------\n\rError Message\n\r\tMessage: %s\n\r--------------------\n\r\x1E"
#define STATUS_MESSAGE_HEADER "\n\r--------------------\n\rStatus Message\n\r\tMessage: %s\n\r--------------------\n\r\x1E"
#define DEBUG_MESSAGE_HEADER "\n\r--------------------\n\rDebug Message\n\r\tMessage: %s\n\r--------------------\n\r\x1E"
#define COMMAND_DATA_MESSAGE_HEADER "\n\r--------------------\n\rCommand Data Message\n\r\tMessage: %s\n\r--------------------\n\r\x1E"

/*--------------------------------------------------------------------------------------------------------*/
/* PRIVATE VARIABLES */
/*--------------------------------------------------------------------------------------------------------*/
#ifndef TELNET_ALLOC
#define TELNET_ALLOC(type)         malloc(sizeof(type))
#define TELNET_FREE(type)          free(type)
#endif

/**
 * @internal
 * @brief Buffer for printing the TOSTRING_BUFFER with additional formatting.
 */
static char MESSAGE_BUFFER[SIZE_TOSTRING_BUFFER];

/**
 * @internal
 * @brief This telnet server will always suppress go ahead generation, regardless of this setting.
 */
static TelnetOpts_t TelnetOptions[] = {
    { .option = TELNET_OPT_SUPPRESS_GA,
      .flags = (0x01 << OPT_FLAG_WILL) },
    { .option = TELNET_OPT_ECHO,
      .flags = (1 << OPT_FLAG_DO) }
};

static TelnetServer_t *g_defaultTelnetServer = NULL;
static unsigned int connect_flag = 0;
/*--------------------------------------------------------------------------------------------------------*/
/* PRIVATE FUNCTION PROTOTYPES */
/*--------------------------------------------------------------------------------------------------------*/

/**
 * @brief read trace log from kfifo and send to tcp.
 */
static unsigned int TelentReadBufferToTcp(TelnetServer_t *server, uint8_t *buffer, unsigned int size);
static void TelentClearSendBuffer(TelnetServer_t *server);
/**
 * @brief Clears the internal message string buffer.
 */
static void ClearToMessageBuffer(void);

/**
 * @brief Creates an initalizes a Telnet server.
 */
static TelnetServer_t* CreateTelnetServer(TelnetServer_t *server);

/**
 * Reads a character from the telnet interface.
 */
static char TelnetRead(TelnetServer_t *telnetServer);

static void TelnetReadProcess(void *arg)
{
    TelnetServer_t *server = (TelnetServer_t*)arg;
    char character;

    if (server == NULL) {
        goto ERR;
    }
    while (1) {
        sys_sem_wait(&server->readSem);
        if (!server->close) {
            while (1) {
                sys_mutex_lock(&server->readMutex);
                character = TelnetRead(server);
                sys_mutex_unlock(&server->readMutex);
                if (character == 0) {
                    break;
                }
                if(character != '\0') {
                    CommandAddChar(server, character);
                } else {
                    break;
                }
            }
        } else {
            break;
        }
    }
ERR:
    if (server != NULL) {
        TRACE(0, "%s: stop this server %p", __func__, server);
        if (server->isDefaultServer == true) {
            server->isDefaultServer = false;
            g_defaultTelnetServer = NULL;
            connect_flag = 0;
        }
        sys_sem_free(&server->readSem);
        sys_mutex_free(&server->readMutex);
        close(server->sockfd);
        TELNET_FREE(server);
        server = NULL;
    }
    sys_thread_exit();
}

static void TelnetSendProcess(void* arg)
{
    TelnetServer_t *server = (TelnetServer_t*)arg;
    unsigned int len;

    if (server == NULL) {
        goto ERR;
    }
    while (1) {
        sys_sem_wait(&server->sendSem);
        if (!server->close) {
            len = TelentReadBufferToTcp(server, server->tcpBuffer, TELNET_BUFFER_TO_TCP);
            if (send(server->sockfd, server->tcpBuffer, len, 0) < 0) {
                TRACE(0, "%s: tcp send error", __func__);
                break;
            }
        } else {
            break;
        }
    }
ERR:
    if (server != NULL) {
        TRACE(0, "%s: stop this server %p", __func__, server);
        TelentClearSendBuffer(server);
        sys_sem_free(&server->sendSem);
        sys_mutex_free(&server->sendMutex);
        if (TelnetGetConsoleIndex() == server->index) {
            TelnetRedirectPritHanlder(NULL, 0);
        }
        sys_sem_signal(&server->readSem);
    }
    sys_thread_exit();
}

void NewClient(void *arg)
{
    int i, nbytes;
    int clientfd;
    TelnetServer_t* server = (TelnetServer_t*)arg;

    if (server == NULL) {
        goto ERR;
    }
    clientfd = server->sockfd;
    nbytes = read(clientfd, server->RecvBuffer, sizeof(server->RecvBuffer));
    do {
        nbytes = recv(clientfd, server->RecvBuffer, sizeof(server->RecvBuffer), 0);
        if (nbytes > 0) { //no error
            TRACE(0, "[Telnet NewClient] Processing received packet len:%d, fd=%d", nbytes, server->sockfd);
            sys_mutex_lock(&server->readMutex);
            for(i = 0; i < nbytes; i++) {
                TelnetProcessCharacter(server, server->RecvBuffer[i]);
            }
            sys_mutex_unlock(&server->readMutex);
            if (server->cmdLen > 0) {
                TelnetWriteString(server, (const char *)server->cmd, server->cmdLen);
                server->cmdLen = 0;
            }
            sys_sem_signal(&server->readSem);
        }

    } while (nbytes > 0);
ERR:
    if (server != NULL) {
        TRACE(0, "%s: tcp receive close", __func__);
        server->close = 1;
        server->isConnected = false;
        sys_sem_signal(&server->sendSem);
    }
    sys_thread_exit();
}

static int TelentWriteToBuffer(TelnetServer_t *server, const char *buffer, unsigned int size)
{
    unsigned int ret = 0;
    unsigned int len;

    if (size == 0 || buffer == NULL)
        return 0;

    sys_mutex_lock(&server->sendMutex);
    ret = kfifo_get_free_space(&server->fifo);
    if (ret <= 0) {
        sys_mutex_unlock(&server->sendMutex);
        return 0;
    }
    len = (ret > size) ? size : ret;
    ret = kfifo_put(&server->fifo, (unsigned char *)buffer, len);
    sys_mutex_unlock(&server->sendMutex);
    return ret;
}

static unsigned int TelentReadBufferToTcp(TelnetServer_t *server, uint8_t *buffer, unsigned int size)
{
    unsigned int ret = 0;
    unsigned int fifolen = 0;
    unsigned int len;

    sys_mutex_lock(&server->sendMutex);
    if (size == 0 || buffer == NULL) {
        sys_mutex_unlock(&server->sendMutex);
        return 0;
    }

    fifolen = kfifo_len(&server->fifo);
    len = (size <= fifolen) ? size : fifolen;
    if (len)
        ret = kfifo_get(&server->fifo, buffer, len);
    sys_mutex_unlock(&server->sendMutex);
    return ret;
}

static void TelentInitSendBuffer(TelnetServer_t *server)
{
    kfifo_init(&server->fifo, server->sendBuffer, TELNET_BUFFER_LENGTH);
    memset(server->sendBuffer, 0, TELNET_BUFFER_LENGTH);
}

static void TelentClearSendBuffer(TelnetServer_t *server)
{
    memset(server->sendBuffer, 0, TELNET_BUFFER_LENGTH);
}

/**
 * @internal
 * Creates and initializes a Telnet server.
 *
 * @param none
 * @retval TelnetServer_t* The structure used to represent the current server.
 */
static TelnetServer_t* CreateTelnetServer(TelnetServer_t *server)
{
    if (server == NULL) {
        TRACE(0, "%s arg is NULL", __func__);
        return NULL;
    }
#ifdef TELNET_DEBUG
    TRACE(0, "[Telnet Server] Allocating memory for server.");
#endif
    /* Allocate structure server to maintain Telnet connection information */
    server->recvWrite = 0;
    server->recvRead = 0;
    server->previous = 0;
    server->cmdLen = 0;
    server->isConnected = false;

    memset(server->recvRingBuffer, 0, sizeof(server->recvRingBuffer));
    memset(server->sendBuffer, 0, sizeof(server->sendBuffer));
    memset(server->tcpBuffer, 0, sizeof(server->tcpBuffer));
    memset(server->cmd, 0, sizeof(server->cmd));
    memset(server->RecvBuffer, 0, sizeof(server->RecvBuffer));
    return server;
}

/**
 * @internal
 * Clears the internal message string buffer.
 *
 * @param none
 * @retval none
 */
static void ClearToMessageBuffer(void)
{
    for (int i = 0; i < SIZE_TOSTRING_BUFFER; ++i) {
        MESSAGE_BUFFER[i] = '\0';
    }
}

/**
 * Initializes the provided TelnetServer_t struct with default values and creates a TCP port for it.
 *
 * @param none
 * @retval TelnetStatus_t
 */
TelnetStatus_t InitializeTelnetServer(void)
{
    int sockfd, newsockfd, clilen;
    struct sockaddr_in serv_addr, cli_addr;
    TelnetServer_t *telnetServer;

    TRACE(0, "%s start, socket", __func__);
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        TRACE(0, "%s:socket error %d", __func__, sockfd);
        return TELNET_ERR_SOCKETCREATE;
    }

    /* Initialize socket structure */
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_len = sizeof(serv_addr);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = PP_HTONS(SOCK_SERVER_PORT);
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    /* Now bind the host address using bind() call.*/
     TRACE(0, "%s start, bind", __func__);
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        TRACE(0, "%s:bind error %d", __func__, sockfd);
        close(sockfd);
        return TELNET_ERR_BIND;
    }
     TRACE(0, "%s start, listen", __func__);
    if (listen(sockfd, 5) != 0) {
        TRACE(0, "%s:listen error %d", __func__, sockfd);
        close(sockfd);
        return TELNET_ERR_LISTEN;
    }
    clilen = sizeof(cli_addr);

    while (1) {
    START:
        TRACE(0, "%s start, accept", __func__);
        newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, (socklen_t *)&clilen);
        if (newsockfd > 0) {
            TRACE(0, "%s start, accept, malloc buffer, sockfd=%d", __func__, newsockfd);
            telnetServer = (TelnetServer_t *)TELNET_ALLOC(TelnetServer_t);
            if (telnetServer == NULL) {
                TRACE(0, "%s out of memory, new telnet client not support, error sockfd=%d", __func__, newsockfd);
                close(newsockfd);
                goto START;
            }
            memset(telnetServer, 0, sizeof(TelnetServer_t));
            telnetServer->index = -1;
            CreateTelnetServer(telnetServer);
            /* Mark that a new client has connected. */
            telnetServer->isConnected = true;
            telnetServer->index = newsockfd;
            telnetServer->sockfd = newsockfd;
            ClearCommandBuffer(telnetServer);
            TelentInitSendBuffer(telnetServer);
            TRACE(0, "%s start, accept, NewClient", __func__);
            telnetServer->threadId = sys_thread_new("NewClient", NewClient, telnetServer, 2048 * 2, osPriorityNormal);
            if (telnetServer->threadId == NULL) {
                close(newsockfd);
            } else {
                sys_thread_new("TelnetReadProcess", TelnetReadProcess, telnetServer, 2048 * 10, osPriorityNormal);
                sys_thread_new("TelnetSendProcess", TelnetSendProcess, telnetServer, 2048 * 10, osPriorityNormal);
                sys_sem_new(&telnetServer->readSem, 0);
                sys_mutex_new(&(telnetServer->readMutex));
                sys_mutex_new(&(telnetServer->sendMutex));
                sys_sem_new(&telnetServer->sendSem, 0);
                /* Do not close the telnet connection until requested. */
                telnetServer->close = 0;
                TelnetWriteDebugMessage(telnetServer, "[TELNET] Telnet Server Connected. Welcome. Press 'enter' to input command");
                if(g_defaultTelnetServer == NULL)
                {
                    //TRACE(0, "%s: create defaultTelnetServer", __func__);
                    telnetServer->isDefaultServer = true;
                    g_defaultTelnetServer = telnetServer;
                    connect_flag = 1;
                }
            }
        }
    }
}

/**
 * Returns the connection status of the Telnet server. Since this implementation supports only
 * one client at a time, this method can be used to determine if an incoming request can be honored
 * as well as allowing other parts of the program to adjust their behavior depending on if a client
 * is connected.
 *
 * @param none
 * @retval bool TRUE if the telnet server has an active connection.
 */
static bool TelnetIsConnected(TelnetServer_t *telnetServer)
{
    if (telnetServer == NULL) {
        TRACE(0, "%s arg is NULL", __func__);
        return false;
    }
    return telnetServer->isConnected;
}

/**
 * Writes a character into the telnet receive buffer.
 *
 * @param character char The character to write.
 * @retval none
 */
void TelnetRecvBufferWrite(TelnetServer_t* telnetServer, char character)
{
    if (telnetServer == NULL) {
        TRACE(0, "%s arg is NULL", __func__);
        return;
    }
    unsigned long ulWrite;
    /* Ignore this character if it is the NULL character. */
    if (character == 0) {
#ifdef TELNET_CHAR_DEBUG
        TRACE(0, "[Telnet Server] Ignorning NULL character.");
#endif
        return;
    }

    /* Ignore this character if it is the second part of a CR/LF or LF/CR sequence. */
    if (((character == '\r') && (telnetServer->previous == '\n'))
        || ((character == '\n') && (telnetServer->previous == '\r'))) {
        return;
    }

    /* Store this character into the receive buffer if there is space for it. */
    ulWrite = telnetServer->recvWrite;
    if (((ulWrite + 1) % sizeof(telnetServer->recvRingBuffer)) != telnetServer->recvRead) {
        telnetServer->recvRingBuffer[ulWrite] = character;
        telnetServer->recvWrite = (ulWrite + 1) % sizeof(telnetServer->recvRingBuffer);
    } else {
#ifdef TELNET_DEBUG
        TRACE(0, "[Telnet Server] Could not store new character because buffer was full.");
#endif
    }
    /* Save this character as the previously received telnet character. */
    telnetServer->previous = character;
}

/**
 * Reads a character from the telnet interface.
 *
 * @param none
 * @retval char The character read from the telnet interface.
 */
static char TelnetRead(TelnetServer_t *telnetServer)
{
    if (telnetServer == NULL) {
        TRACE(0, "%s arg is NULL", __func__);
    }
    if (TelnetIsConnected(telnetServer) == true) {
        unsigned int read;
        char ret = 0;
        /* Return a NULL if there is no data in the receive buffer. */
        read = telnetServer->recvRead;
        if (read == telnetServer->recvWrite) {
            return (0);
        }
        /* Read the next byte from the receive buffer. */
        ret = telnetServer->recvRingBuffer[read];
        telnetServer->recvRead = (read + 1) % sizeof(telnetServer->recvRingBuffer);
        /* Return the byte that was read. */
        return (ret);
    }
    return 0;
}

/**
 * Writes a string to the specified Telnet server. Disables Ethernet
 * interrupts during this process in order to prevent an intervening
 * interrupt from corrupting the output buffer.
 *
 * @param string char* Pointer to a C-String to write to the interface.
 * @retval none
 */
int TelnetWriteString(TelnetServer_t *telnetServer, const char *string, int len)
{
    int ret = 0;

    if (telnetServer == NULL && g_defaultTelnetServer) {
        telnetServer = g_defaultTelnetServer;
    }
    if (telnetServer == NULL || len == 0) {
        return 0;
    }
    ret = TelentWriteToBuffer(telnetServer, string, len);
    sys_sem_signal(&telnetServer->sendSem);
    return ret;
}

/**
 * This function will handle a WILL request for a telnet option.  If it is an
 * option that is known by the telnet server, a DO response will be generated
 * if the option is not already enabled.  For unknown options, a DONT response
 * will always be generated.
 *
 * The response (if any) is written into the telnet transmit buffer.

 * @param option char Option for the WILL command.
 * @retval none
 */
void TelnetProcessWill(TelnetServer_t* telnetServer, char option)
{
    unsigned long ulIdx;
#ifdef TELNET_CHAR_DEBUG
    TRACE(0, "[Telnet Server] Processing WILL command with option: %c/0x%02X", option, option);
#endif
    /* Loop through the known options. */
    for (ulIdx = 0; ulIdx < (sizeof(TelnetOptions) / sizeof(TelnetOptions[0])); ulIdx++) {
        /* See if this option matches the option in question. */
        if (TelnetOptions[ulIdx].option == option) {
            /* See if the WILL flag for this option has already been set. */
            if (((TelnetOptions[ulIdx].flags >> OPT_FLAG_WILL) & 0x01) == 0) {
                /* Set the WILL flag for this option. */
                TelnetOptions[ulIdx].flags = (TelnetOptions[ulIdx].flags & 0xFD) | (0x01 << OPT_FLAG_WILL);
                /* Send a DO response to this option. */
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_DO;
                telnetServer->cmd[telnetServer->cmdLen++] = option;
            }
            /* Return without any further processing. */
            return;
        }
    }
    /* This option is not recognized, so send a DONT response. */
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_DONT;
    telnetServer->cmd[telnetServer->cmdLen++] = option;
}

/**
 * This function will handle a WONT request for a telnet option.  If it is an
 * option that is known by the telnet server, a DONT response will be generated
 * if the option is not already disabled.  For unknown options, a DONT response
 * will always be generated.
 *
 * The response (if any) is written into the telnet transmit buffer.
 *
 * @param server Pointer to the server to process.
 * @param option char Option for the WONT command.
 * @retval none
 */
void TelnetProcessWont(TelnetServer_t* telnetServer, char option)
{
    unsigned long ulIdx;
#ifdef TELNET_CHAR_DEBUG
    TRACE(0, "[Telnet Server] Processing WONT command with option: %c/0x%02X", option, option);
#endif
    /* Loop through the known options. */
    for (ulIdx = 0; ulIdx < (sizeof(TelnetOptions) / sizeof(TelnetOptions[0])); ulIdx++) {
        /* See if this option matches the option in question. */
        if (TelnetOptions[ulIdx].option == option) {
            /* See if the WILL flag for this option is currently set. */
            if (((TelnetOptions[ulIdx].flags >> OPT_FLAG_WILL) & 0x01) == 1) {
                /* Clear the WILL flag for this option. */
                TelnetOptions[ulIdx].flags = (TelnetOptions[ulIdx].flags & 0xFD) | 0x00;
                /* Send a DONT response to this option. */
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_DONT;
                telnetServer->cmd[telnetServer->cmdLen++] = option;
            }
            /* Return without any further processing. */
            return;
        }
    }
    /* This option is not recognized, so send a DONT response. */
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_DONT;
    telnetServer->cmd[telnetServer->cmdLen++] = option;
}

/**
 * This function will handle a DO request for a telnet option.  If it is an
 * option that is known by the telnet server, a WILL response will be generated
 * if the option is not already enabled.  For unknown options, a WONT response
 * will always be generated.
 *
 * The response (if any) is written into the telnet transmit buffer.
 *
 * @param option char Option for the DO command.
 * @return none
 */
void TelnetProcessDo(TelnetServer_t* telnetServer, char option)
{
    unsigned long ulIdx;
#ifdef TELNET_CHAR_DEBUG
    TRACE(0, "[Telnet Server] Processing DO command with option: %c/0x%02X", option, option);
#endif
    /* Loop through the known options. */
    for (ulIdx = 0; ulIdx < (sizeof(TelnetOptions) / sizeof(TelnetOptions[0])); ulIdx++) {
        /* See if this option matches the option in question. */
        if (TelnetOptions[ulIdx].option == option) {
            /* See if the DO flag for this option has already been set. */
            if (((TelnetOptions[ulIdx].flags >> OPT_FLAG_DO) & 0x01) == 0) {
                /* Set the DO flag for this option. */
                TelnetOptions[ulIdx].flags = (TelnetOptions[ulIdx].flags & 0xFB) | (0x01 << OPT_FLAG_DO);
                /* Send a WILL response to this option. */
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_WILL;
                telnetServer->cmd[telnetServer->cmdLen++] = option;
            }
            /* Return without any further processing. */
            return;
        }
    }
    // This option is not recognized, so send a WONT response.
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_WONT;
    telnetServer->cmd[telnetServer->cmdLen++] = option;
}

/**
 * This funciton will handle a DONT request for a telnet option.  If it is an
 * option that is known by the telnet server, a WONT response will be generated
 * if the option is not already disabled.  For unknown options, a WONT resopnse
 * will always be generated.
 *
 * The response (if any) is written into the telnet transmit buffer.
 *
 * @param option char Option for the DONT command.
 * @return none
 */
void TelnetProcessDont(TelnetServer_t* telnetServer, char option)
{
    unsigned long ulIdx;
#ifdef TELNET_CHAR_DEBUG
    TRACE(0, "[Telnet Server] Processing DONT command with option: %c/0x%02X", option, option);
#endif
    /* Loop through the known options. */
    for (ulIdx = 0; ulIdx < (sizeof(TelnetOptions) / sizeof(TelnetOptions[0])); ulIdx++) {
        /* See if this option matches the option in question. */
        if (TelnetOptions[ulIdx].option == option) {
            /* See if the DO flag for this option is currently set. */
            if (((TelnetOptions[ulIdx].flags >> OPT_FLAG_DO) & 0x01) == 1) {
                /* Clear the DO flag for this option. */
                TelnetOptions[ulIdx].flags = (TelnetOptions[ulIdx].flags & 0xFB) | 0x00;
                /* Send a WONT response to this option. */
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
                telnetServer->cmd[telnetServer->cmdLen++] = TELNET_WONT;
                telnetServer->cmd[telnetServer->cmdLen++] = option;
            }
            /* Return without any further processing. */
            return;
        }
    }
    /* This option is not recognized, so send a WONT response. */
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_IAC;
    telnetServer->cmd[telnetServer->cmdLen++] = TELNET_WONT;
    telnetServer->cmd[telnetServer->cmdLen++] = option;
}

/*
 * This function processes a character received from the telnet port, handling
 * the interpretation of telnet commands (as indicated by the telnet interpret
 * as command (IAC) byte).
 *
 * @param character char The character to process.
 * @retval none
 */
void TelnetProcessCharacter(TelnetServer_t* telnetServer, char character)
{
#ifdef TELNET_CHAR_DEBUG
    TRACE(0, "[Telnet Server] Processing Character: %c/0x%02X", character, character);
#endif
    /* Determine the current state of the telnet command parser. */
    switch (telnetServer->state) {
    /* The normal state of the parser, were each character is either sent
     to the UART or is a telnet IAC character. */
    case STATE_NORMAL: {
        /* See if this character is the IAC character. */
        if (character == TELNET_IAC) {
            /* Skip this character and go to the IAC state. */
            telnetServer->state = STATE_IAC;
        } else {
            /* Write this character to the receive buffer. */
            TelnetRecvBufferWrite(telnetServer, character);
        }
        break;
    }
        /* The previous character was the IAC character. */
    case STATE_IAC: {
        /* Determine how to interpret this character. */
        switch (character) {
        /* See if this character is also an IAC character. */
        case TELNET_IAC: {
            /* Write 0xff to the receive buffer. */
            TelnetRecvBufferWrite(telnetServer, 0xff);
            /* Switch back to normal mode. */
            telnetServer->state = STATE_NORMAL;
            /* This character has been handled. */
            break;
        }
            /* See if this character is the WILL request. */
        case TELNET_WILL: {
            /* Switch to the WILL mode; the next character will have
             the option in question. */
            telnetServer->state = STATE_WILL;
            /* This character has been handled. */
            break;
        }
            /* See if this character is the WONT request. */
        case TELNET_WONT: {
            /* Switch to the WONT mode; the next character will have
             the option in question. */
            telnetServer->state = STATE_WONT;
            /* This character has been handled. */
            break;
        }
            /* See if this character is the DO request. */
        case TELNET_DO: {
            /* Switch to the DO mode; the next character will have the
             option in question. */
            telnetServer->state = STATE_DO;
            /* This character has been handled. */
            break;
        }
            /* See if this character is the DONT request. */
        case TELNET_DONT: {
            /* Switch to the DONT mode; the next character will have
             the option in question. */
            telnetServer->state = STATE_DONT;
            /* This character has been handled. */
            break;
        }
            /* See if this character is the AYT request. */
        case TELNET_AYT: {
            /* Send a short string back to the client so that it knows
             that the server is still alive. */
            telnetServer->cmd[telnetServer->cmdLen++] = '\r';
            telnetServer->cmd[telnetServer->cmdLen++] = '\n';
            telnetServer->cmd[telnetServer->cmdLen++] = '[';
            telnetServer->cmd[telnetServer->cmdLen++] = 'Y';
            telnetServer->cmd[telnetServer->cmdLen++] = 'e';
            telnetServer->cmd[telnetServer->cmdLen++] = 's';
            telnetServer->cmd[telnetServer->cmdLen++] = ']';
            telnetServer->cmd[telnetServer->cmdLen++] = '\r';
            telnetServer->cmd[telnetServer->cmdLen++] = '\n';
            /* Switch back to normal mode. */
            telnetServer->state = STATE_NORMAL;
            /* This character has been handled. */
            break;
        }
            /* Explicitly ignore the GA and NOP request, plus provide a
             catch-all ignore for unrecognized requests. */
        case TELNET_GA:
        case TELNET_NOP:
        default: {
            /* Switch back to normal mode. */
            telnetServer->state = STATE_NORMAL;
            /* This character has been handled. */
            break;
        }
        }
        /* This state has been handled. */
        break;
    }
        /* The previous character sequence was IAC WILL. */
    case STATE_WILL: {
        /* Process the WILL request on this option. */
        TelnetProcessWill(telnetServer, character);
        /* Switch back to normal mode. */
        telnetServer->state = STATE_NORMAL;
        /* This state has been handled. */
        break;
    }
        /* The previous character sequence was IAC WONT. */
    case STATE_WONT: {
        /* Process the WONT request on this option. */
        TelnetProcessWont(telnetServer, character);
        /* Switch back to normal mode. */
        telnetServer->state = STATE_NORMAL;
        /* This state has been handled. */
        break;
    }
        /* The previous character sequence was IAC DO. */
    case STATE_DO: {
        /* Process the DO request on this option. */
        TelnetProcessDo(telnetServer, character);
        /* Switch back to normal mode. */
        telnetServer->state = STATE_NORMAL;
        /* This state has been handled. */
        break;
    }
        /* The previous character sequence was IAC DONT. */
    case STATE_DONT: {
        /* Process the DONT request on this option. */
        TelnetProcessDont(telnetServer, character);
        /* Switch back to normal mode. */
        telnetServer->state = STATE_NORMAL;
        /* This state has been handled. */
        break;
    }
        /* A catch-all for unknown states.  This should never be reached, but
         is provided just in case it is ever needed. */
    default: {
        /* Switch back to normal mode. */
        telnetServer->state = STATE_NORMAL;
        /* This state has been handled. */
        break;
    }
    }
}

/**
 * Print a message to the telnet connection formatted as an error.
 *
 * @param message char* Pointer to the string to send
 * @retval none
 */
void TelnetWriteErrorMessage(TelnetServer_t* telnetServer, char* message)
{
    if (TelnetIsConnected(telnetServer) == true) {
        ClearToMessageBuffer();
        char* character = message;
        uint8_t count = 0;
        while (*character) {
            character++;
            count++;
        }
        //uint16_t n = snprintf(MESSAGE_BUFFER, sizeof(MESSAGE_BUFFER), ERROR_MESSAGE_HEADER, message);
        if (count > 0) {
            TelnetWriteString(telnetServer, message, count);
        }
    }
}

/**
 * Print a message to the telnet connection formatted as a status.
 *
 * @param message char* Pointer to the string to send
 * @retval none
 */
void TelnetWriteStatusMessage(TelnetServer_t* telnetServer, char* message)
{
    if (TelnetIsConnected(telnetServer) == true) {
        ClearToMessageBuffer();
        uint8_t count = 0;
        char* character = message;
        while (*character) {
            ++character;
            ++count;
        }
        //uint16_t n = snprintf(MESSAGE_BUFFER, sizeof(MESSAGE_BUFFER), STATUS_MESSAGE_HEADER, message);
        if (count > 0) {
            TelnetWriteString(telnetServer, message, count);
        }
    }
}

/**
 * Print a message to the telnet connection formatted as a debug.
 *
 * @param message char* Pointer to the string to send
 * @retval none
 */
void TelnetWriteDebugMessage(TelnetServer_t *telnetServer, char* message)
{
    if (TelnetIsConnected(telnetServer) == true) {
        ClearToMessageBuffer();
        uint8_t count = 0;
        char* character = message;
        while (*character) {
            ++character;
            ++count;
        }
        //uint16_t n = snprintf(MESSAGE_BUFFER, sizeof(MESSAGE_BUFFER), DEBUG_MESSAGE_HEADER, message);
        if (count > 0) {
            TelnetWriteString(telnetServer, message, count);
        }
    }
}

/**
 * Print a message to the telnet connection formatted as a command data.
 *
 * @param message char* Pointer to the string to send
 * @retval none
 */
void TelnetWriteCommandDataMessage(TelnetServer_t *telnetServer, char* message)
{
    if (TelnetIsConnected(telnetServer) == true) {
        ClearToMessageBuffer();
        uint8_t count = 0;
        char* character = message;
        while (*character) {
            ++character;
            ++count;
        }
        //uint16_t n = snprintf(MESSAGE_BUFFER, sizeof(MESSAGE_BUFFER), COMMAND_DATA_MESSAGE_HEADER, message);
        if (count > 0) {
            TelnetWriteString(telnetServer, message, count);
        }
    }
}

/**
 * Print a message to the telnet connection formatted as a command data.
 *
 * @param message none
 * @retval Telnet server connect flag
 */
unsigned int read_telnet_connect_flag(void)
{
    return connect_flag;
}