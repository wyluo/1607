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
#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"
#include "net_memory.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "mbedtls_client.h"
//#include "threading_alt.h"
#include "mbedtls/platform.h"
#include "mbedtls/certs.h"
#include "mbedtls/debug.h"
#ifdef MBEDTLS_THREADING_ALT
#include "threading_alt.h"
#endif

#define _LOG_TAG "[mbedtls_client] "

#define MBEDTLS_CLIENT_DEBUG
#ifdef MBEDTLS_CLIENT_DEBUG
#define MBEDTLS_CLIENT_LOG_DBG(str,...) TRACE(0, _LOG_TAG"%s:%d "str, \
                        __FUNCTION__, __LINE__, ##__VA_ARGS__)
#else
#define MBEDTLS_CLIENT_LOG_DBG(str,...)
#endif
#define MBEDTLS_CLIENT_LOG(str,...) TRACE(0, _LOG_TAG"%s:%d "str, \
                        __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define MBEDTLS_CLIENT_LOG_ERR(str,...) TRACE(0, _LOG_TAG"%s:%d err:"""str, \
                        __FUNCTION__, __LINE__, ##__VA_ARGS__)

#include "mbedtls/platform_util.h"
void mbedtls_param_failed( const char *failure_condition,
                           const char *file,
                           int line )
{
    MBEDTLS_CLIENT_LOG_DBG( "%s:%i: Input param failed - %s\n",
                    file, line, failure_condition );
    mbedtls_exit( MBEDTLS_EXIT_FAILURE );
}

static void __mbedtls_library_debug(void *ctx, int level, const char *file, 
                                    int line, const char *str)
{
    MBEDTLS_CLIENT_LOG_DBG("<mbedtls_lib> %s:%d %s", file, line, str);
}

int __mbedtls_client_trans_encrypted_poll(void* ctx, unsigned char* output,
                                            size_t len, size_t* olen) 
{
    uint16_t i;
    for (i = 0; i < len; i++) 
    {
        output[i] = rand() & 0xFF;
    }

    *olen = len;
    MBEDTLS_CLIENT_LOG_DBG("trans_encrypted_poll: len = %d", len);
    return 0;
}

void *mbedtls_client_calloc(size_t count, size_t size)
{
    return nts_calloc(count, size);
}

void mbedtls_client_free(void *rmem)
{
    nts_free(rmem);
}

#define DEBUG_LEVEL 0
int mbedtls_client_init(mbedtls_context_t **p_context)
{
    int ret;
    const char *pers = "mbedtls_client";
    
    *p_context = mbedtls_client_calloc(1, sizeof(mbedtls_context_t));
    if(*p_context == NULL)
    {
        MBEDTLS_CLIENT_LOG_ERR("mbedtls_context_t calloc fail, no mem");
        return MBEDTLS_CLIENT_ERR_NO_MEM;
    }
#ifdef MBEDTLS_THREADING_ALT
    mbedtls_threading_set_alt(mbedtlsThreading_MutexInit, mbedtlsThreading_MutexFree, mbedtlsThreading_MutexLock, mbedtlsThreading_MutexUnlock);
#endif
#if defined(MBEDTLS_DEBUG_C)
    mbedtls_debug_set_threshold(DEBUG_LEVEL);
#endif
    /* Config TLS for multi threading */
    mbedtls_context_t *context = (*p_context);
    mbedtls_ssl_init(&(context->ssl));
    mbedtls_net_init(&(context->server_fd));
    mbedtls_ssl_config_init(&(context->conf));
    mbedtls_ctr_drbg_init(&(context->ctr_drbg));
    mbedtls_entropy_init(&(context->entropy));
    mbedtls_x509_crt_init(&(context->default_cacert));  
    mbedtls_x509_crt_init(&(context->cacert));  
    mbedtls_x509_crt_init(&(context->clicert)); 
    mbedtls_pk_init(&(context->pkey));
    (&(context->ssl))->conf = &(context->conf);

    // refer ssl->conf->f_dbg( ssl->conf->p_dbg, level, file, line, idstr );
    //mbedtls_debug_set_threshold(0); // 2 (flow check) // 3(return error code check)
    mbedtls_ssl_conf_dbg(&(context->conf), __mbedtls_library_debug, stdout);

    ret = mbedtls_entropy_add_source(&(context->entropy), 
                __mbedtls_client_trans_encrypted_poll, NULL, 128, 1);
    if (ret != 0)
    {
        MBEDTLS_CLIENT_LOG_DBG("mbedtls_entropy_add_source failed: %d", ret);
        return ret;
    }
    
    ret = mbedtls_ctr_drbg_seed(&(context->ctr_drbg), mbedtls_entropy_func, 
        &(context->entropy), (const unsigned char *) pers, strlen(pers));
    if (ret != 0) {
        MBEDTLS_CLIENT_LOG_DBG("mbedtls_ctr_drbg_seed returned %d", ret);
        mbedtls_client_deinit(context);
        *p_context = NULL;
        return ret;
    }

    mbedtls_ssl_conf_rng(&(context->conf), mbedtls_ctr_drbg_random, 
                            &(context->ctr_drbg));
#if 1 // disable it, app need config the root CA
    MBEDTLS_CLIENT_LOG_DBG("Loading the mbedtls default test CA pem certificate...");
    ret = mbedtls_x509_crt_parse(&(context->default_cacert), 
        (const unsigned char *)mbedtls_test_cas_pem, mbedtls_test_cas_pem_len);
    if (ret < 0) 
    {
        MBEDTLS_CLIENT_LOG_DBG("mbedtls_x509_crt_parse mbedtls_test_cas_pem returned -0x%x", -ret);
        mbedtls_client_deinit(context);
        *p_context = NULL;
        return MBEDTLS_CLIENT_ERR_FAILED;
    }
#endif
    return MBEDTLS_CLIENT_OK;
}

int mbedtls_client_deinit(mbedtls_context_t *context)
{    
    mbedtls_ssl_config_free(&(context->conf));
    mbedtls_ssl_free(&(context->ssl));

    mbedtls_ctr_drbg_free(&(context->ctr_drbg));
    mbedtls_entropy_free(&(context->entropy));

    mbedtls_x509_crt_free(&(context->default_cacert));
    mbedtls_x509_crt_free(&(context->cacert));
    mbedtls_x509_crt_free(&(context->clicert));
    mbedtls_pk_free(&(context->pkey));

    mbedtls_client_free(context);
#ifdef MBEDTLS_THREADING_ALT
    mbedtls_threading_free_alt();
#endif
    context = NULL;
    MBEDTLS_CLIENT_LOG("done");

    return MBEDTLS_CLIENT_OK;
}

int mbedtls_client_add_root_ca(mbedtls_context_t *context, 
                            const unsigned char *ca_buf, size_t ca_buflen)
{
    MBEDTLS_CLIENT_LOG("Loading the CA root certificate, len=%d", ca_buflen);

    int ret = mbedtls_x509_crt_parse(&(context->cacert), ca_buf, ca_buflen);
    if (ret < 0) {
        MBEDTLS_CLIENT_LOG("mbedtls_x509_crt_parse len=%d returned -0x%x", ca_buflen, -ret);
        return MBEDTLS_CLIENT_ERR_FAILED;
    }
    mbedtls_ssl_conf_ca_chain(&(context->conf), &(context->cacert), NULL);
    context->has_ca = 1;

    return MBEDTLS_CLIENT_OK;
}

int mbedtls_client_add_client_crt(mbedtls_context_t *context, 
        const unsigned char *ca_buf, size_t ca_buflen, const unsigned char *key, 
        size_t keylen, const unsigned char *pwd, size_t pwdlen)
{
    MBEDTLS_CLIENT_LOG_DBG("Loading the Client certificate...");

    if ((ca_buf == NULL) || (key == NULL))
    {
        MBEDTLS_CLIENT_LOG_ERR("no ca or key!");
        return MBEDTLS_CLIENT_ERR_FAILED;
    }

    int ret = mbedtls_x509_crt_parse(&(context->clicert), ca_buf, ca_buflen);
    if (ret < 0) 
    {
        MBEDTLS_CLIENT_LOG_DBG("mbedtls_x509_crt_parse returned -0x%x", -ret);
        return MBEDTLS_CLIENT_ERR_FAILED;
    }
    
    ret = mbedtls_pk_parse_key(&(context->pkey), key, keylen, pwd, pwdlen);
    if(ret != 0) 
    {
        MBEDTLS_CLIENT_LOG_ERR("__mbedtls_client_x509_init fail");
        return MBEDTLS_CLIENT_ERR_FAILED;
    }

    if((ret = mbedtls_ssl_conf_own_cert(&(context->conf), &(context->clicert), 
                                        &(context->pkey))) != 0) {
        MBEDTLS_CLIENT_LOG_ERR(" mbedtls_ssl_conf_own_cert returned %d", ret);
        return MBEDTLS_CLIENT_ERR_FAILED;
    }

    return MBEDTLS_CLIENT_OK;
}

int mbedtls_client_open(mbedtls_context_t *context, const char *host, 
        const char *port, const char **alpn_list, int auth, int timeout)
{
    int ret;
    MBEDTLS_CLIENT_LOG("0x6800[TIMEOUT] 0x7280[CONN_EOF] 0x7780[FATAL_ALERT_MESSAGE] 0x7800[PEER_VERIFY_FAILED] 0x7880[PEER_CLOSE_NOTIFY]");

    // check ca first, use default ca pem if no customer ca
    if (context->has_ca == 0)
    {
        mbedtls_ssl_conf_ca_chain(&(context->conf), &(context->default_cacert), NULL);
    }
    
/*  // configure ALPN
    const char *alpn_list[3];
    memset((void *) alpn_list, 0, sizeof(alpn_list));
    alpn_list[0] = "h2";
    alpn_list[1] = "http/1.1";
    alpn_list[2] = NULL;
*/
    if (alpn_list != NULL)
    {
        if((ret = mbedtls_ssl_conf_alpn_protocols(&(context->conf), alpn_list)) != 0)
        {
             MBEDTLS_CLIENT_LOG_ERR(" failed\n  ! mbedtls_ssl_conf_alpn_protocols returned %d", ret );
             return ret;
        }
    }

    MBEDTLS_CLIENT_LOG_DBG("Setting up the SSL/TLS structure...");

    ret = mbedtls_ssl_config_defaults(&(context->conf), MBEDTLS_SSL_IS_CLIENT, 
                    MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
    if (ret != MBEDTLS_CLIENT_OK) {
        MBEDTLS_CLIENT_LOG_ERR("mbedtls_ssl_config_defaults returned %d", ret);
        return ret;
    }
    MBEDTLS_CLIENT_LOG_DBG("Setting hostname for TLS session...");

    /* Hostname set here should match CN in server certificate */
    if ((ret = mbedtls_ssl_set_hostname(&(context->ssl), host)) != 0) {
        MBEDTLS_CLIENT_LOG_ERR("mbedtls_ssl_set_hostname returned -0x%x", -ret);
        return ret;
    }
    
    /* MBEDTLS_SSL_VERIFY_OPTIONAL is bad for security, in this example it will print
     a warning if CA verification fails but it will continue to connect.

     You should consider using MBEDTLS_SSL_VERIFY_REQUIRED in your own code.
     */
    mbedtls_ssl_conf_authmode(&(context->conf), (auth == 1) ? MBEDTLS_SSL_VERIFY_REQUIRED : 
                                                        MBEDTLS_SSL_VERIFY_OPTIONAL);

    ret = mbedtls_ssl_setup(&(context->ssl), &(context->conf));
    if (ret != 0) {
        MBEDTLS_CLIENT_LOG_ERR("mbedtls_ssl_setup returned -0x%x", -ret);
        return ret;
    }

    MBEDTLS_CLIENT_LOG("Connecting to %s:%s", host, port);

    ret = mbedtls_net_connect(&(context->server_fd), host, port, MBEDTLS_NET_PROTO_TCP);
    if (ret != 0)
    {
        MBEDTLS_CLIENT_LOG_ERR("mbedtls_net_connect returned -0x%x", -ret);
        return ret;
    }

    mbedtls_ssl_set_bio(&(context->ssl), &(context->server_fd), 
        mbedtls_net_send, mbedtls_net_recv, mbedtls_net_recv_timeout);
    //mbedtls_ssl_set_timer_cb(&(context->ssl), &(context->timer), 
    //    mbedtls_timing_set_delay, mbedtls_timing_get_delay);
    //mbedtls_net_set_block(&(context->conf));

    MBEDTLS_CLIENT_LOG("Connected. Performing the SSL/TLS handshake...");

    mbedtls_ssl_conf_handshake_timeout(&(context->conf), 1000, timeout); // min 1s
    mbedtls_ssl_conf_read_timeout(&(context->conf), timeout);

    while ((ret = mbedtls_ssl_handshake(&(context->ssl))) != 0)
    {
        if ((ret != MBEDTLS_ERR_SSL_WANT_READ) && (ret != MBEDTLS_ERR_SSL_WANT_WRITE))
        {
            MBEDTLS_CLIENT_LOG_ERR("mbedtls_ssl_handshake returned -0x%x", -ret);
            if( ret == MBEDTLS_ERR_X509_CERT_VERIFY_FAILED )
            {
                char vrfy_buf[512];
                uint32_t flags = mbedtls_ssl_get_verify_result(&(context->ssl));
    
                mbedtls_x509_crt_verify_info( vrfy_buf, sizeof( vrfy_buf ), "  ! ", flags );
    
                MBEDTLS_CLIENT_LOG_DBG( "%s\n", vrfy_buf );
            }
            mbedtls_net_free(&(context->server_fd));
            return ret;
        }
    }

    if (alpn_list != NULL)
    {
        /* ALPN negotiated protocol */
        const char *alp = mbedtls_ssl_get_alpn_protocol(&(context->ssl));
        MBEDTLS_CLIENT_LOG("server support Application Layer Protocol is %s",
                        alp ? alp : "(none)");
    }

    /* verify certificate */
    if (auth == 1)
    {
        MBEDTLS_CLIENT_LOG("Verifying peer X.509 certificate...");
        uint32_t flags = mbedtls_ssl_get_verify_result(&(context->ssl));
        if (flags != 0)
        {
            /* In real life, we probably want to close connection if ret != 0 */
            MBEDTLS_CLIENT_LOG("Failed to verify peer certificate!");
            char buf[512];
            mbedtls_x509_crt_verify_info((char *) buf, sizeof(buf), "  ! ", flags);
            MBEDTLS_CLIENT_LOG("verification info: %s", buf);
        }
        else
        {
            MBEDTLS_CLIENT_LOG("Certificate verified.");
        }
    }

    return MBEDTLS_CLIENT_OK;
}

int mbedtls_client_close(mbedtls_context_t *context)
{
    mbedtls_ssl_context *ssl = &(context->ssl);
    int ret = 0;
    do 
    {
        ret = mbedtls_ssl_close_notify(ssl);
    } while(ret == MBEDTLS_ERR_SSL_WANT_WRITE);
    mbedtls_net_free(&(context->server_fd));
    MBEDTLS_CLIENT_LOG("done");
    return MBEDTLS_CLIENT_OK;
}

int mbedtls_client_close2(mbedtls_context_t *context, int normal_close)
{
    mbedtls_ssl_context *ssl = &(context->ssl);
    int ret = 0;

    if (normal_close == 1)
    {
        do 
        {
            ret = mbedtls_ssl_close_notify(ssl);
        } while(ret == MBEDTLS_ERR_SSL_WANT_WRITE);
    }

    mbedtls_net_free(&(context->server_fd));
    MBEDTLS_CLIENT_LOG("done");
    return MBEDTLS_CLIENT_OK;
}

#define _MBEDTLS_SEND_TIMEOUT 5000
int mbedtls_client_send(mbedtls_context_t *context, const unsigned char *buf, 
                        size_t len)
{
    size_t _len = len, tx_len = 0;
    int ret = 0;
    mbedtls_ssl_context *ssl = &(context->ssl);
    int _stick = TICKS_TO_MS(hal_sys_timer_get());
    
    while (tx_len < _len) 
    {
        ret = mbedtls_ssl_write(ssl, buf, len);
        if (ret > 0) 
        {
            tx_len += ret;
            buf += ret;
            len -= ret;
        } 
        else if ((ret == MBEDTLS_ERR_SSL_TIMEOUT) 
                || (ret == MBEDTLS_ERR_SSL_WANT_WRITE))
        {
            //MBEDTLS_CLIENT_LOG_DBG("MBEDTLS_ERR_SSL_TIMEOUT or MBEDTLS_ERR_SSL_WANT_WRITE, break");
            break;
        }
        else if (ret == MBEDTLS_ERR_NET_SEND_FAILED) // ignore send fail
        {
            ret = MBEDTLS_ERR_SSL_TIMEOUT;
        }
        else
        {
            MBEDTLS_CLIENT_LOG_ERR("ret=-0x%x, connect fail", -ret);
            return ret;
        }

        if (TICKS_TO_MS(hal_sys_timer_get())-_stick > _MBEDTLS_SEND_TIMEOUT)
        {
            ret = MBEDTLS_ERR_SSL_TIMEOUT;
            MBEDTLS_CLIENT_LOG("sent %d[remain %d], timeout <%dms>", tx_len, len, TICKS_TO_MS(hal_sys_timer_get())-_stick);
            break;
        }
    }

    //MBEDTLS_CLIENT_LOG_DBG("mbedtls_ssl_write len=%d, write %dbytes done\n", _len, tx_len);

    return (tx_len>0)?tx_len:ret;
}

int mbedtls_client_recv(mbedtls_context_t *context, unsigned char *buf, size_t len)
{
    size_t rx_len = 0;
    int ret;
    
    while (len > 0) 
    {
        ret = mbedtls_ssl_read(&(context->ssl), buf, len);
        if (ret > 0) 
        {
            rx_len += ret;
            buf += ret;
            len -= ret;
        } 
        else if ((ret == MBEDTLS_ERR_SSL_TIMEOUT) 
                || (ret == MBEDTLS_ERR_SSL_WANT_READ))
        {
            //MBEDTLS_CLIENT_LOG_DBG("MBEDTLS_ERR_SSL_TIMEOUT or MBEDTLS_ERR_SSL_WANT_READ, break");
            break;
        }
        else if (ret == 0) // it means ERR_CLSD -15 at netconn_recv_data_tcp
        {
            MBEDTLS_CLIENT_LOG_ERR("ret=-0x%x, connect closed by peer", -ret);
            ret = MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY;
            return ret;
        }
        else
        {
            MBEDTLS_CLIENT_LOG_ERR("ret=-0x%x, connect fail", -ret);
            return ret;
        }
    }
    
    //MBEDTLS_CLIENT_LOG_DBG("mbedtls_ssl_read len=%d, read %dbytes\n", _len, rx_len);
    
    return rx_len;
}

int mbedtls_client_recv_header(mbedtls_context_t *context, unsigned char *buf, 
                                size_t len)
{
    size_t rx_len = 0;
    int ret, _len = 1, i = 0;

    while (len > 0) 
    {
        ret = mbedtls_ssl_read(&(context->ssl), buf, _len); // read one by one
        if (ret == _len) 
        {
            rx_len += _len;
            buf += _len;
            len -= _len;
            if((rx_len > 4) && (strncmp((const char *)(buf - 4), "\r\n\r\n", 4) == 0))
            {
                MBEDTLS_CLIENT_LOG_DBG("hit header tail, now rx_len=%d", rx_len);
                break;
            }
        } 
        else if ((ret == MBEDTLS_ERR_SSL_TIMEOUT) 
                || (ret == MBEDTLS_ERR_SSL_WANT_READ))
        {
            MBEDTLS_CLIENT_LOG_DBG(
                "MBEDTLS_ERR_SSL_TIMEOUT or MBEDTLS_ERR_SSL_WANT_READ");
            osDelay(1000);
            i++;
            if (i<5)
                continue;
            else 
                break;
        }
        else
        {
            MBEDTLS_CLIENT_LOG_ERR("ret=-0x%x, connect fail", -ret);
            return ret;
        }
    }
    MBEDTLS_CLIENT_LOG_DBG("mbedtls_ssl_read response header %dbytes\n", rx_len);

    return rx_len;
}

int mbedtls_client_set_timeout(mbedtls_context_t *context, uint32_t timeout)
{
    mbedtls_ssl_conf_read_timeout(&(context->conf), timeout);

    return MBEDTLS_CLIENT_OK;
}

