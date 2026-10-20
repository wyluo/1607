/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#include <stdlib.h>
#include <string.h>
#include "librws.h"
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif

#ifdef UTILS_ESHELL_EN

static int aiot_ws_result = -1;

static void on_socket_received_text(rws_socket socket, const char * text, const unsigned int length, bool is_finished)
{
    char buff[8*1024];
    memcpy(buff, text, length);
    buff[length] = 0;

    printf("\nSocket text: %s", text);
    aiot_ws_result = 2;
}

static void on_socket_received_bin(rws_socket socket, const void * data, const unsigned int length, bool is_finished)
{
    char buff[8*1024];
    memcpy(buff, data, length);
    buff[length] = 0;

    printf("\nSocket bin: <%s>", buff);
    aiot_ws_result = 1;
}

static void on_socket_connected(rws_socket socket)
{
    const char * test_send_text =
        "{\"version\":\"1.0\",\"supportedConnectionTypes\":[\"websocket\"],\"minimumVersion\":\"1.0\",\"channel\":\"/meta/handshake\"}";

    printf("\nSocket connected");

    rws_socket_send_text(socket, test_send_text);
    aiot_ws_result = 0;
}

static void on_socket_disconnected(rws_socket socket)
{
    rws_error error = rws_socket_get_error(socket);
    if (error)
    {
        printf("\nSocket disconnect with code, error: %i, %s",
               rws_error_get_code(error),
               rws_error_get_description(error));
        aiot_ws_result = 3;
    }
}

static void do_rws_test(int argc, char *argv[])
{
    static rws_socket socket;
    int timeout = 10000;
    int ws_port = 80;
    int wss_port = 443;

    aiot_ws_result = -1;
    if (argc >= 2 && strcmp(argv[1], "off") == 0) {
        if (socket != NULL) {
            rws_socket_disconnect_and_release(socket);
            socket = NULL;
        }
    } else {
        if (socket != NULL) {
            rws_socket_disconnect_and_release(socket);
            socket = NULL;
        }
        socket = rws_socket_create(); // create and store socket handle
        ASSERT(socket, "Failed to create socket!");

        if (argc >= 4) {
            ws_port = atoi(argv[3]);
            wss_port = atoi(argv[3]);
        }

        if (argc >= 2) {
            rws_socket_set_scheme(socket, argv[1]);
            rws_socket_set_port(socket, (!strcmp(argv[1], "wss")) ? wss_port : ws_port);
        } else {
            rws_socket_set_scheme(socket, "wss");
            rws_socket_set_port(socket, wss_port);
        }
        if (argc >= 3) {
            rws_socket_set_host(socket, argv[2]);
        } else {
            rws_socket_set_host(socket, "echo.websocket.org");
        }
        rws_socket_set_path(socket, "/");

        rws_socket_set_on_disconnected(socket, &on_socket_disconnected);
        rws_socket_set_on_connected(socket, &on_socket_connected);
        rws_socket_set_on_received_text(socket, &on_socket_received_text);
        rws_socket_set_on_received_bin(socket, &on_socket_received_bin);

        rws_socket_connect(socket);

        int i = 0;
        while (aiot_ws_result <= 0) {
            osDelay(100);
            if (socket != NULL) {
                rws_socket_send_text(socket, "123");
            }
            if (100 * i++ >= timeout)
                break;
        }
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rws", "rws ws/wss echo.websocket.org <port> Or 'rws off' close", do_rws_test);
#endif// UTILS_ESHELL_EN
