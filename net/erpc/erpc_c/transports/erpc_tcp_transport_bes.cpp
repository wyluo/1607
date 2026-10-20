/*
 * Copyright (c) 2015, Freescale Semiconductor, Inc.
 * Copyright 2016 NXP
 * Copyright 2021 ACRIOS Systems s.r.o.
 * All rights reserved.
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "erpc_tcp_transport.hpp"
#include "erpc_debug.h"
#include "easy_thread.h"
#include "sock_utils.h"
#include <cstdio>
#include <string>

extern "C" {
// Set this to 1 to enable debug logging.
// TODO fix issue with the transport not working on Linux if debug logging is disabled.
//#define TCP_TRANSPORT_DEBUG_LOG (1)

#if TCP_TRANSPORT_DEBUG_LOG
#if ERPC_HAS_POSIX
#include <err.h>
#endif
#endif
#include <errno.h>

#include <netdb.h>
#include <sys/socket.h>

#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
}

using namespace erpc;

#if TCP_TRANSPORT_DEBUG_LOG
#define TCP_DEBUG_PRINT(_fmt_, ...) printf(_fmt_, ##__VA_ARGS__)
#define TCP_DEBUG_ERR(_msg_) err(errno, _msg_)
#else
#define TCP_DEBUG_PRINT(_fmt_, ...)
#define TCP_DEBUG_ERR(_msg_)
#endif

////////////////////////////////////////////////////////////////////////////////
// Code
////////////////////////////////////////////////////////////////////////////////

TCPTransport::TCPTransport(bool isServer) :
m_isServer(isServer), m_host(NULL), m_port(0),m_socket(-1),m_serverThread(NULL), m_runServer(true)
{

}

TCPTransport::TCPTransport(const char *host, uint16_t port, bool isServer) :
m_isServer(isServer), m_host(host), m_port(port),m_socket(-1),m_serverThread(NULL), m_runServer(true)
{

}

TCPTransport::~TCPTransport(void) {}

void TCPTransport::configure(const char *host, uint16_t port)
{
    m_host = host;
    m_port = port;
}

erpc_status_t TCPTransport::open(void)
{
    erpc_status_t status;
    if (m_isServer) {
        m_runServer = true;
        easy_thread_attr_t attr = easy_thread_get_attr((char*)("adhoc_s_work_thread"), 8 * 1024, serverThreadStub, this);
        m_serverThread = (void*)easy_thread_open(&attr);
        CHECK_RET_RETURN(!m_serverThread, kErpcStatus_Fail, "easy_thread_open");
        easy_thread_start((easy_thread_ctx_t*)m_serverThread);
        status = kErpcStatus_Success;
        return status;
    }

    return connectClient();
}

erpc_status_t TCPTransport::connectClient(void)
{
    erpc_status_t status = kErpcStatus_Success;
    CHECK_RET_RETURN(m_socket != -1, kErpcStatus_Success, "socket already connected");
    int set;
    m_socket = sock_utils_connect_tcp_server((char*)m_host, m_port);
    dprt("m_socket %d", m_socket);
    if (m_socket >= 0) {
        set = 1;
        if (setsockopt(m_socket, IPPROTO_TCP, TCP_NODELAY, (void *)&set, sizeof(int)) < 0) {
            ::close(m_socket);
            TCP_DEBUG_ERR("setsockopt failed");
            status = kErpcStatus_Fail;
        }
        dprt("connect %s:%d success", m_host, m_port);
    }
#if 0
    struct addrinfo hints = {};
    char portString[8];
    struct addrinfo *res0;
    int result, set;
    int sock = -1;
    struct addrinfo *res;
    if (m_socket != -1)
    {
        TCP_DEBUG_PRINT("%s", "socket already connected\n");
    }
    else
    {
        // Fill in hints structure for getaddrinfo.
        hints.ai_flags = AI_NUMERICSERV;
        hints.ai_family = PF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;

        // Convert port number to a string.
        result = snprintf(portString, sizeof(portString), "%d", m_port);
        if (result < 0)
        {
            TCP_DEBUG_ERR("snprintf failed");
            status = kErpcStatus_Fail;
        }

        if (status == kErpcStatus_Success)
        {
            // Perform the name lookup.
            result = getaddrinfo(m_host, portString, &hints, &res0);
            if (result != 0)
            {
                // TODO check EAI_NONAME
                TCP_DEBUG_ERR("gettaddrinfo failed");
                status = kErpcStatus_UnknownName;
            }
        }

        if (status == kErpcStatus_Success)
        {
            // Iterate over result addresses and try to connect. Exit the loop on the first successful
            // connection.
            for (res = res0; res; res = res->ai_next)
            {
                // Create the socket.
                sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
                if (sock < 0)
                {
                    continue;
                }

                // Attempt to connect.
                if (connect(sock, res->ai_addr, res->ai_addrlen) < 0)
                {
                    ::close(sock);
                    sock = -1;
                    continue;
                }

                // Exit the loop for the first successful connection.
                break;
            }

            // Free the result list.
            freeaddrinfo(res0);

            // Check if we were able to open a connection.
            if (sock < 0)
            {
                // TODO check EADDRNOTAVAIL:
                TCP_DEBUG_ERR("connecting failed");
                status = kErpcStatus_ConnectionFailure;
            }
        }

        if (status == kErpcStatus_Success) {
            set = 1;
            if (setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, (void *)&set, sizeof(int)) < 0)
            {
                ::close(sock);
                TCP_DEBUG_ERR("setsockopt failed");
                status = kErpcStatus_Fail;
            }
        }

        if (status == kErpcStatus_Success)
        {
// On some systems (BSD) we can disable SIGPIPE on the socket. For others (Linux), we have to
// ignore SIGPIPE.
#if defined(SO_NOSIGPIPE)

            // Disable SIGPIPE for this socket. This will cause write() to return an EPIPE statusor if the
            // other side has disappeared instead of our process receiving a SIGPIPE.
            set = 1;
            if (setsockopt(sock, SOL_SOCKET, SO_NOSIGPIPE, (void *)&set, sizeof(int)) < 0)
            {
                ::close(sock);
                TCP_DEBUG_ERR("setsockopt failed");
                status = kErpcStatus_Fail;
            }
        }

        if (status == kErpcStatus_Success)
        {
#else
            // globally disable the SIGPIPE signal
#if !defined(__MINGW32__) && !defined(__ZEPHYR__)
            signal(SIGPIPE, SIG_IGN);
#endif
#endif // defined(SO_NOSIGPIPE)
            m_socket = sock;
        }
    }
#endif
    return status;
}

erpc_status_t TCPTransport::close(bool stopServer)
{
    if (m_isServer && stopServer) {
        m_runServer = false;
        dprt("sss");
        if (m_serverThread) { easy_thread_close((easy_thread_ctx_t*)m_serverThread); m_serverThread = NULL; }
        dprt("bbb");
    }

    if (m_socket != -1) {
        ::close(m_socket);
        m_socket = -1;
    }
    return kErpcStatus_Success;
}

erpc_status_t TCPTransport::underlyingReceive(uint8_t *data, uint32_t size) {
    ssize_t length;
    erpc_status_t status = kErpcStatus_Success;

    // Block until we have a valid connection.
    while (m_socket <= 0) {
        // Sleep 10 ms.
        Thread::sleep(10000);
    }

    // Loop until all requested data is received.
    while (size > 0U) {
        length = read(m_socket, data, size);
        // Length will be zero if the connection is closed.
        if (length > 0) {
            // HEX_CHAR_DUMP("read:", data, length);
            size -= length;
            data += length;
        } else {
            if (length == 0) {
                // close socket, not server
                ::close(m_socket);
                m_socket = -1;
                dprt("connect closed by peer");
                status = kErpcStatus_ConnectionClosed;
            } else {
                status = kErpcStatus_ReceiveFailed;
            }
            break;
        }
    }

    return status;
}

erpc_status_t TCPTransport::underlyingSend(const uint8_t *data, uint32_t size)
{
    erpc_status_t status = kErpcStatus_Success;
    ssize_t result;
    CHECK_RET_RETURN(m_socket <= 0, kErpcStatus_ConnectionFailure, "m_scocket <= 0");

    // Loop until all data is sent.
    while (size > 0U) {
        result = write(m_socket, data, size);
        if (result >= 0) {
            // HEX_CHAR_DUMP("write:", data, result);
            size -= result;
            data += result;
        } else {
            if (result == EPIPE) {
                // close socket, not server
                ::close(m_socket);
                m_socket = -1;
                status = kErpcStatus_ConnectionClosed;
            } else {
                status = kErpcStatus_SendFailed;
            }
            break;
        }
    }
    return status;
}

void TCPTransport::serverThread(void) {
    int yes = 1;

    int serverSocket;
    int result;
    struct sockaddr_in incomingAddress;
    socklen_t incomingAddressLength;
    int incomingSocket;
    struct sockaddr_in serverAddress;

    TCP_DEBUG_PRINT("%s", "in server thread\n");

    // Create socket.
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    CHECK_RET_RETURN_NULL(serverSocket < 0, "failed to create server socket");
    do {
        // Fill in address struct.
        (void)memset(&serverAddress, 0, sizeof(serverAddress));
        serverAddress.sin_family = AF_INET;
        serverAddress.sin_addr.s_addr = INADDR_ANY; // htonl(local ? INADDR_LOOPBACK : INADDR_ANY);
        serverAddress.sin_port = htons(m_port);

        // Turn on reuse address option.
        result = setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (const void *)&yes, sizeof(yes));
        CHECK_RET_BREAK(result < 0, "setsockopt failed");
        result = bind(serverSocket, (struct sockaddr *)&serverAddress, sizeof(serverAddress));
        CHECK_RET_BREAK(result < 0, "bind failed");
        result = listen(serverSocket, 2);
        CHECK_RET_BREAK(result < 0, "listen failed");

        TCP_DEBUG_PRINT("%s", "Listening for connections\n");
        int max_fd = 0;
        fd_set rset;
        fd_set allset;
        FD_ZERO(&rset);
        FD_ZERO(&allset);
        FD_SET(serverSocket, &allset);

        while (m_runServer){
            rset = allset;
            if (serverSocket > max_fd) { max_fd = serverSocket; }
            int timeout_ms = 1000;
            struct timeval tv;
            tv.tv_sec = timeout_ms / 1000;
            tv.tv_usec = (timeout_ms % 1000) * 1000;
            int ret = select(max_fd + 1, &rset, NULL, NULL, &tv);
            if (ret <= 0) { continue; }

            if(!FD_ISSET(serverSocket, &rset)) { continue; }

            if (m_socket >= 0) { ::close(m_socket); m_socket = -1; }  // If a new connection arrives, close the old one.

            incomingAddressLength = sizeof(struct sockaddr);
            // we should use select() otherwise we can't end the server properly
            incomingSocket = accept(serverSocket, (struct sockaddr*)&incomingAddress, &incomingAddressLength);
            if (incomingSocket > 0) {
                printf("cli:ip=%s,port=%d\n", inet_ntoa(incomingAddress.sin_addr), ntohs(incomingAddress.sin_port)); 
                m_socket = incomingSocket;
                yes = 1;
                setsockopt(m_socket, IPPROTO_TCP, TCP_NODELAY, (void *)&yes, sizeof(yes));
            } else {
                TCP_DEBUG_ERR("accept failed");
            }
        }
    } while(0); 
    ::close(serverSocket);
}

void TCPTransport::serverThreadStub(void* handle_thread, void *arg)
{
    TCPTransport *This = reinterpret_cast<TCPTransport *>(arg);

    TCP_DEBUG_PRINT("in serverThreadStub (arg=%p)\n", arg);
    if (This != NULL) {
        This->serverThread();
    }
}

bool TCPTransport::hasMessage(void) {
    if (m_socket < 0) { return false; }
    int ret = -1;
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(m_socket, &rfds);
    int timeout_ms = 1000;
    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    ret = select(m_socket + 1, &rfds, NULL, NULL, &tv);
    if (ret > 0) {
        return true;
    } else {
        return false;
    }
}

bool TCPTransport::hasConnected(void) {
    if (m_socket < 0) { return false; }
    return true;
}

int TCPTransport::TcpReceive(uint8_t *data, uint32_t size) {
    return this->underlyingReceive(data, size);
}
int TCPTransport::TcpSend(uint8_t *data, uint32_t size) {
    return this->underlyingSend(data, size);
}