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
#include "wifi_eap_config.h"
#include "bwifi_interface.h"
#include "openssl/pem.h"
#include "openssl/x509.h"
#include "openssl/rsa.h"
#include "openssl/pkcs12.h"
#include "openssl/ssl.h"
#include "openssl/err.h"

int client_cert_pem_to_der(char *pem_data, u8 **der_data, u32 *len)
{
    const char *pem_cert = pem_data;

    BIO *bio_mem = BIO_new_mem_buf((void *)pem_cert, -1);
    if (!bio_mem) {
        printf("Error creating BIO\n");
        return -1;
    }

    X509 *cert = PEM_read_bio_X509(bio_mem, NULL, 0, NULL);
    if (!cert) {
        printf("Error reading PEM certificate\n");
        BIO_free(bio_mem);
        return -1;
    }

    BIO *bio_out = BIO_new(BIO_s_mem());
    if (!bio_out) {
        printf("Error creating output BIO\n");
        X509_free(cert);
        BIO_free(bio_mem);
        return -1;
    }

    i2d_X509_bio(bio_out, cert);
    char *der_str;
    long der_len = BIO_get_mem_data(bio_out, &der_str);

    *der_data = malloc(der_len);
    memcpy(*der_data, der_str, der_len);
    *len = der_len;

    BIO_free(bio_out);
    X509_free(cert);
    BIO_free(bio_mem);
    OPENSSL_free(der_str);

    return 0;
}

int client_key_pem_to_der(char *pem_data, u8 **der_data, u32 *len)
{
    const char *pem_private_key = pem_data;

    BIO *bio_mem = BIO_new_mem_buf((void *)pem_private_key, -1);
    if (!bio_mem) {
        printf("Error creating BIO\n");
        return -1;
    }

    EVP_PKEY *pkey = PEM_read_bio_PrivateKey(bio_mem, NULL, 0, NULL);
    if (!pkey) {
        printf("Error reading PEM private key\n");
        BIO_free(bio_mem);
        return -1;
    }

    RSA *rsa = EVP_PKEY_get1_RSA(pkey);
    if (!rsa) {
        printf("Error extracting RSA key\n");
        EVP_PKEY_free(pkey);
        BIO_free(bio_mem);
        return -1;
    }

    unsigned char *der_str = NULL;
    int der_len = i2d_RSAPrivateKey(rsa, &der_str);
    if (der_len < 0) {
        printf("Error converting private key to DER format\n");
        RSA_free(rsa);
        EVP_PKEY_free(pkey);
        BIO_free(bio_mem);
        return -1;
    }

    *der_data = malloc(der_len);
    memcpy(*der_data, der_str, der_len);
    *len = der_len;

    // Clean up
    RSA_free(rsa);
    EVP_PKEY_free(pkey);
    BIO_free(bio_mem);
    OPENSSL_free(der_str);

    return 0;
}

int wifi_eap_config_set(char *client_cert_data, char *client_key_data)
{
    u8 *client_cert = NULL;
    u32 client_cert_len = 0;
    u8 *client_key = NULL;
    u32 client_key_len = 0;

    if (client_cert_pem_to_der(client_cert_data, &client_cert, &client_cert_len))
        return -1;

    if (client_key_pem_to_der(client_key_data, &client_key, &client_key_len))
        return -1;

    bwifi_set_eap_config(client_cert, client_cert_len, client_key, client_key_len);

    free(client_cert);

    free(client_key);

    return 0;
}
