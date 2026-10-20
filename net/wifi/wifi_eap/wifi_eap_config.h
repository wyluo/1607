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
#ifndef _WIFI_EAP_CONFIG_H_
#define _WIFI_EAP_CONFIG_H_

#ifdef IEEE8021X_SUPPORT

int wifi_eap_config_set(char *client_cert_data, char *client_key_data);

#define CLIENT_CERT_DEMO \
        "Certificate:\r\n" \
            "Data:\r\n" \
                "Version: 1 (0x0)\r\n" \
                "Serial Number: 2 (0x2)\r\n" \
                "Signature Algorithm: sha512WithRSAEncryption\r\n" \
                "Issuer: O=EAP-TLS, CN=Certificate Authority\r\n" \
                "Validity\r\n" \
                    "Not Before: Aug 13 12:09:46 2024 GMT\r\n" \
                    "Not After : Jul 20 12:09:46 2124 GMT\r\n" \
                "Subject: O=EAP-TLS, CN=user1\r\n" \
                "Subject Public Key Info:\r\n" \
                    "Public Key Algorithm: rsaEncryption\r\n" \
                        "Public-Key: (4096 bit)\r\n" \
                        "Modulus:\r\n" \
                            "00:b3:6c:5b:23:3d:66:2c:60:b0:10:2a:91:14:5a:\r\n" \
                            "6d:dd:96:76:69:9b:c3:69:86:cb:1f:50:97:f3:49:\r\n" \
                            "98:22:bd:6e:9d:8b:1a:b9:50:93:6b:d7:14:17:64:\r\n" \
                            "60:47:bd:da:26:38:7d:0f:40:33:3b:1a:62:25:94:\r\n" \
                            "82:12:21:0a:48:e0:27:80:76:cb:da:60:2b:5b:12:\r\n" \
                            "6f:eb:2f:86:0d:db:f8:97:31:81:f1:f5:2c:19:2e:\r\n" \
                            "ab:d8:dd:c1:4e:45:66:0d:1c:c4:18:62:b6:27:17:\r\n" \
                            "d4:95:59:bd:ac:6d:64:a8:02:9d:87:04:f6:b6:0e:\r\n" \
                            "26:12:67:9c:5b:78:3a:f3:4e:63:09:66:d1:07:2c:\r\n" \
                            "cc:f5:4b:f3:e2:bd:23:19:99:59:61:ee:50:96:b6:\r\n" \
                            "fb:f6:a3:84:7f:e2:71:04:5e:43:37:8a:40:7a:30:\r\n" \
                            "e1:e6:4b:a2:78:c7:bb:bd:e5:9e:11:88:98:09:71:\r\n" \
                            "ed:95:c1:bc:17:2e:ad:7b:aa:ec:2a:7f:25:08:52:\r\n" \
                            "81:63:4f:b9:b4:85:4b:9a:97:96:ec:9c:c2:ac:43:\r\n" \
                            "ec:b1:98:ad:42:7d:cd:27:6d:b1:2b:6c:32:62:9c:\r\n" \
                            "b7:a0:fe:4b:93:3d:c2:7f:ad:4c:50:b7:18:5d:8b:\r\n" \
                            "c7:b3:2c:88:f5:43:76:ab:5b:73:6b:a9:f2:c6:53:\r\n" \
                            "4d:57:e0:77:96:35:81:22:7f:e8:51:cd:a4:20:a3:\r\n" \
                            "b4:66:d6:7a:99:50:93:d5:51:3c:a8:34:ef:29:7d:\r\n" \
                            "d7:99:f9:bf:46:da:7b:73:2f:1f:66:79:4f:8b:31:\r\n" \
                            "ea:02:e7:f5:6b:70:8b:13:f0:d7:e2:68:86:8c:3f:\r\n" \
                            "6d:12:21:9d:e9:60:5d:78:45:27:c0:6a:71:71:e6:\r\n" \
                            "9e:3a:2d:03:2e:0e:2f:7e:b4:2f:f3:e3:50:6c:61:\r\n" \
                            "76:78:18:e5:30:fb:f1:64:f3:34:b8:da:7d:2a:00:\r\n" \
                            "b3:69:46:e2:4b:2c:55:0b:47:71:22:32:bb:9e:16:\r\n" \
                            "ba:6d:16:38:bf:a5:64:75:04:f8:ef:08:3f:2b:07:\r\n" \
                            "5e:c3:b1:79:72:1a:a4:ae:ef:57:45:76:d7:25:32:\r\n" \
                            "20:22:8c:a3:95:0b:05:12:d2:2a:a7:c1:6f:55:bf:\r\n" \
                            "67:fb:7a:3a:89:12:31:c8:fc:ad:ee:62:a9:77:29:\r\n" \
                            "bd:d8:46:dd:5d:b0:0a:c3:b5:2f:33:2f:08:e3:af:\r\n" \
                            "76:07:9c:4a:c4:84:8b:ba:6a:e6:5a:4e:c6:b6:8d:\r\n" \
                            "a1:23:bb:e1:a0:ac:c9:8d:82:f9:db:a2:58:24:b8:\r\n" \
                            "bb:2a:b2:d5:f0:e0:2e:64:29:93:99:2c:68:1d:52:\r\n" \
                            "85:0d:d6:7f:d0:40:aa:8f:36:d0:d8:5a:48:19:24:\r\n" \
                            "f5:33:e1\r\n" \
                        "Exponent: 65537 (0x10001)\r\n" \
            "Signature Algorithm: sha512WithRSAEncryption\r\n" \
            "Signature Value:\r\n" \
                "85:4e:e4:dc:bf:a2:ec:31:82:47:0e:71:ce:9d:39:fb:af:3b:\r\n" \
                "63:71:c2:69:f4:d4:5c:1b:7e:be:13:f9:fa:03:ad:40:54:2c:\r\n" \
                "a9:34:00:34:37:ac:36:50:8f:ec:25:a6:3c:f2:68:4c:97:e3:\r\n" \
                "e7:23:9f:0a:4e:ce:51:eb:1b:54:f2:1d:bb:cd:b5:9b:d4:c4:\r\n" \
                "1e:84:c1:1c:60:56:a5:c5:ec:6d:92:30:1f:64:82:86:13:ae:\r\n" \
                "05:6a:bb:2d:77:5b:64:5a:0f:1e:de:d8:db:80:d1:e5:5c:fb:\r\n" \
                "d6:42:d7:71:7c:96:fb:df:d6:79:1b:40:23:e7:5c:28:41:02:\r\n" \
                "4c:c6:9c:c4:3f:3d:d2:e9:de:aa:cd:41:2c:57:61:c1:0c:10:\r\n" \
                "18:ca:38:d1:ed:4a:1f:c0:65:47:f0:cf:e4:71:1d:32:88:74:\r\n" \
                "e2:fd:d9:e1:11:63:76:86:42:f2:0a:52:31:5d:34:9b:6d:39:\r\n" \
                "67:e7:a6:37:9c:95:d4:3f:25:2d:31:7d:a9:bf:2b:96:d9:47:\r\n" \
                "84:50:85:40:b0:c1:19:35:ce:0d:fd:e6:fa:47:5c:18:88:c0:\r\n" \
                "58:69:30:62:13:59:18:c9:aa:66:45:59:7c:16:c9:7a:aa:c5:\r\n" \
                "68:59:2f:5c:25:9c:a1:70:db:e0:d0:81:e4:23:00:48:fb:d4:\r\n" \
                "40:23:2f:5f:bd:8c:c6:46:3b:b1:d3:6e:db:d1:30:d7:99:6c:\r\n" \
                "64:d8:68:8e:70:e7:21:1f:16:b9:58:15:77:4a:a3:7d:4c:6a:\r\n" \
                "69:3f:79:f6:77:fa:e4:54:cb:3c:e6:bd:00:cc:71:b3:77:08:\r\n" \
                "85:58:f5:07:1f:76:5a:5d:69:1e:fa:82:b8:88:c9:6b:42:e9:\r\n" \
                "0d:2b:f9:77:06:b3:16:f3:4a:aa:70:ea:a6:40:7e:fb:88:df:\r\n" \
                "c8:f3:87:ab:05:ab:1e:bf:b8:5e:bf:4e:31:32:66:dc:ef:a1:\r\n" \
                "be:c7:86:5f:27:1c:5d:b7:fc:b5:15:ad:09:86:cb:f5:bb:dd:\r\n" \
                "93:36:8c:b7:36:42:bb:5d:d3:98:66:fb:b6:61:3d:93:40:62:\r\n" \
                "ea:15:85:4e:7f:cc:d4:d0:53:0e:96:c5:6a:e0:1e:79:76:08:\r\n" \
                "8b:b1:32:f4:17:b0:65:8c:c6:57:8b:b0:cc:4b:30:8f:f5:b7:\r\n" \
                "78:02:44:24:89:5d:9f:64:79:19:fe:dd:66:04:e4:a5:07:88:\r\n" \
                "3a:f6:e6:ea:1f:6e:03:80:bf:c3:f4:38:9d:e2:bb:04:8d:99:\r\n" \
                "b7:9b:e8:12:ce:7e:fe:41:c8:fd:95:d0:ca:88:2a:82:d5:d6:\r\n" \
                "62:36:65:1e:f4:27:4a:1e:5e:b2:e1:ab:71:7b:4b:84:c7:bc:\r\n" \
                "31:ff:c6:2d:08:ea:e8:82\r\n" \
        "-----BEGIN CERTIFICATE-----\r\n" \
        "MIIEyjCCArICAQIwDQYJKoZIhvcNAQENBQAwMjEQMA4GA1UECgwHRUFQLVRMUzEe\r\n" \
        "MBwGA1UEAwwVQ2VydGlmaWNhdGUgQXV0aG9yaXR5MCAXDTI0MDgxMzEyMDk0NloY\r\n" \
        "DzIxMjQwNzIwMTIwOTQ2WjAiMRAwDgYDVQQKDAdFQVAtVExTMQ4wDAYDVQQDDAV1\r\n" \
        "c2VyMTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBALNsWyM9ZixgsBAq\r\n" \
        "kRRabd2Wdmmbw2mGyx9Ql/NJmCK9bp2LGrlQk2vXFBdkYEe92iY4fQ9AMzsaYiWU\r\n" \
        "ghIhCkjgJ4B2y9pgK1sSb+svhg3b+JcxgfH1LBkuq9jdwU5FZg0cxBhiticX1JVZ\r\n" \
        "vaxtZKgCnYcE9rYOJhJnnFt4OvNOYwlm0QcszPVL8+K9IxmZWWHuUJa2+/ajhH/i\r\n" \
        "cQReQzeKQHow4eZLonjHu73lnhGImAlx7ZXBvBcurXuq7Cp/JQhSgWNPubSFS5qX\r\n" \
        "luycwqxD7LGYrUJ9zSdtsStsMmKct6D+S5M9wn+tTFC3GF2Lx7MsiPVDdqtbc2up\r\n" \
        "8sZTTVfgd5Y1gSJ/6FHNpCCjtGbWeplQk9VRPKg07yl915n5v0bae3MvH2Z5T4sx\r\n" \
        "6gLn9WtwixPw1+Johow/bRIhnelgXXhFJ8BqcXHmnjotAy4OL360L/PjUGxhdngY\r\n" \
        "5TD78WTzNLjafSoAs2lG4kssVQtHcSIyu54Wum0WOL+lZHUE+O8IPysHXsOxeXIa\r\n" \
        "pK7vV0V21yUyICKMo5ULBRLSKqfBb1W/Z/t6OokSMcj8re5iqXcpvdhG3V2wCsO1\r\n" \
        "LzMvCOOvdgecSsSEi7pq5lpOxraNoSO74aCsyY2C+duiWCS4uyqy1fDgLmQpk5ks\r\n" \
        "aB1ShQ3Wf9BAqo820NhaSBkk9TPhAgMBAAEwDQYJKoZIhvcNAQENBQADggIBAIVO\r\n" \
        "5Ny/ouwxgkcOcc6dOfuvO2Nxwmn01Fwbfr4T+foDrUBULKk0ADQ3rDZQj+wlpjzy\r\n" \
        "aEyX4+cjnwpOzlHrG1TyHbvNtZvUxB6EwRxgVqXF7G2SMB9kgoYTrgVquy13W2Ra\r\n" \
        "Dx7e2NuA0eVc+9ZC13F8lvvf1nkbQCPnXChBAkzGnMQ/PdLp3qrNQSxXYcEMEBjK\r\n" \
        "ONHtSh/AZUfwz+RxHTKIdOL92eERY3aGQvIKUjFdNJttOWfnpjecldQ/JS0xfam/\r\n" \
        "K5bZR4RQhUCwwRk1zg395vpHXBiIwFhpMGITWRjJqmZFWXwWyXqqxWhZL1wlnKFw\r\n" \
        "2+DQgeQjAEj71EAjL1+9jMZGO7HTbtvRMNeZbGTYaI5w5yEfFrlYFXdKo31Mamk/\r\n" \
        "efZ3+uRUyzzmvQDMcbN3CIVY9QcfdlpdaR76griIyWtC6Q0r+XcGsxbzSqpw6qZA\r\n" \
        "fvuI38jzh6sFqx6/uF6/TjEyZtzvob7Hhl8nHF23/LUVrQmGy/W73ZM2jLc2Qrtd\r\n" \
        "05hm+7ZhPZNAYuoVhU5/zNTQUw6WxWrgHnl2CIuxMvQXsGWMxleLsMxLMI/1t3gC\r\n" \
        "RCSJXZ9keRn+3WYE5KUHiDr25uofbgOAv8P0OJ3iuwSNmbeb6BLOfv5ByP2V0MqI\r\n" \
        "KoLV1mI2ZR70J0oeXrLhq3F7S4THvDH/xi0I6uiC\r\n" \
        "-----END CERTIFICATE-----\r\n"

#define CLIENT_KEY_DEMO \
        "-----BEGIN PRIVATE KEY-----\r\n" \
        "MIIJQgIBADANBgkqhkiG9w0BAQEFAASCCSwwggkoAgEAAoICAQCzbFsjPWYsYLAQ\r\n" \
        "KpEUWm3dlnZpm8NphssfUJfzSZgivW6dixq5UJNr1xQXZGBHvdomOH0PQDM7GmIl\r\n" \
        "lIISIQpI4CeAdsvaYCtbEm/rL4YN2/iXMYHx9SwZLqvY3cFORWYNHMQYYrYnF9SV\r\n" \
        "Wb2sbWSoAp2HBPa2DiYSZ5xbeDrzTmMJZtEHLMz1S/PivSMZmVlh7lCWtvv2o4R/\r\n" \
        "4nEEXkM3ikB6MOHmS6J4x7u95Z4RiJgJce2VwbwXLq17quwqfyUIUoFjT7m0hUua\r\n" \
        "l5bsnMKsQ+yxmK1Cfc0nbbErbDJinLeg/kuTPcJ/rUxQtxhdi8ezLIj1Q3arW3Nr\r\n" \
        "qfLGU01X4HeWNYEif+hRzaQgo7Rm1nqZUJPVUTyoNO8pfdeZ+b9G2ntzLx9meU+L\r\n" \
        "MeoC5/VrcIsT8NfiaIaMP20SIZ3pYF14RSfAanFx5p46LQMuDi9+tC/z41BsYXZ4\r\n" \
        "GOUw+/Fk8zS42n0qALNpRuJLLFULR3EiMrueFrptFji/pWR1BPjvCD8rB17DsXly\r\n" \
        "GqSu71dFdtclMiAijKOVCwUS0iqnwW9Vv2f7ejqJEjHI/K3uYql3Kb3YRt1dsArD\r\n" \
        "tS8zLwjjr3YHnErEhIu6auZaTsa2jaEju+GgrMmNgvnbolgkuLsqstXw4C5kKZOZ\r\n" \
        "LGgdUoUN1n/QQKqPNtDYWkgZJPUz4QIDAQABAoICACG7qgjeltKaHQ/1CNDETaqf\r\n" \
        "CsVBQUSaUJ8jFmZpvD4v0lexWwVjVkwspDzfpNBoK9cKwMx4vAkNJU2+dZP1/UqF\r\n" \
        "Rjf7XclBUnVtanhTt4bsh/jZGH7GoxNa+Hkt/BV8q7qkYWPaTzfbXZ70v9nmuUlz\r\n" \
        "MG29q6q/zz2fmECEQsUSxED0wTDxpdkqfgBvoeVCtRDZ7vHfFlEhHhyzFJ+HH2kW\r\n" \
        "R5gRj68uIi5GExCZVpYiUb9Y2ZvR0EylfH1nPb6hp/NAG85xo08CzpuSi5ARyvH7\r\n" \
        "VUlwlIaPQ15525j33yM2JroQhWH59xLtII9+VQjlalbP9THzjKCb8X/Y9GmAKOae\r\n" \
        "3Mp80f9mmQDHq0PZ+BjyvxNQpfuHis1vaubUu3dx7EJGaDqAE+xOh9uiJ8mnunyn\r\n" \
        "/sOsXRHg0yt/FrPaio0JdSDhdu9b9fWCAnG80rDBkq+dyUqRu/D1Vn7OsuAET1DI\r\n" \
        "P6bzAnahj5khSQ0J1HXMLOerRfeGrLSiNFKaTJH4/SkTY0xOMPubbyXZDf/okaCT\r\n" \
        "I5meXd6H0I64kbCQgLoLL/5lJffw41TzLQT0xazcTGfcWdW2W9q5of6shvI9quug\r\n" \
        "fRG1io2zMuhgS4Myhci0JhubLXLWCARR8cz8ivIz5f6aiMkAaf6ogYo1ZV2SRvU6\r\n" \
        "G1spljyZK8QiawILvnrfAoIBAQC7QbsXN+4wOaSqSXeSAoJK7rYzGC+idBzRzGPg\r\n" \
        "5yNt19IIWlqm4YYvRbAZMzj3+F9kYwKYwqPgTDccFOv9R3Za/TR00Wi4tF1C8O0/\r\n" \
        "7cBCFkJsrsBZ8czlHuz63vAiCef+2N+SJWxJMUxe16BFMxIwq8iN7LE+JaHjnzWx\r\n" \
        "e7jtXiFkRWPlYFwWjimNOSrnwi6s97YiAjjyAIn8zc5XyeLigonFpZVAaaPe2n3Z\r\n" \
        "x/M3oYzWPCZX9Qb66QIdw/ZZhpV7/CpXPIMCidqVZ7pJC8xX9XzPOGJMiU+A3VwY\r\n" \
        "BbaZ/WU/HK/ZiPTg3iTAOStk5i/jrlVPyxODCqlHnWzEpuSjAoIBAQD1SnA4THYx\r\n" \
        "Mczxkn9S6fsslgkJ0nLSJheNeMLwwbY6twg6XalsJzi3PMQGFDcTu1faA3ykg+/8\r\n" \
        "8J7egcwMlN8J8YdLaW36vcRT5TyRvZAIIk+aKqtdmnIKkdxO/cWe7DZ/2teYqCeC\r\n" \
        "4EopFE/HXXw1NFz+2gYrfF1FIiufwoqhzvji3o5u9HzvJHnMouBBhHb1VYCetSCd\r\n" \
        "7ZwoRY8f665XG2ME61aC4cedSC+kiCP0CjU13//Hi3RrIZAXLsLx+D+mHiQ68T8i\r\n" \
        "UWqWPgfPxgFDRdSgk2LkNO6xq/5tRGaaJpb0BaOGLHNV4IqKbBy++e5fAtxf1+gA\r\n" \
        "rpCYSf1hGEmrAoIBAAOCO8s3lRL6QYefUMo/mcllp6xVa68TleaoecahDhzkyl61\r\n" \
        "srUlzKneGGqgdxTOZpsu78GFBCUTyISSL8nTKPiTfgQiWF/9oTG76fYkslGKsTvw\r\n" \
        "GlKVIU25wp8Axmcc4Gf6EFZgtSK59cBhMfOZ/WFEFsHyCXAsrFfjh9IHi3OHLAEA\r\n" \
        "+9o0cAVMLKMkyxUEonNDQPpqKD8Am5VNFey3L7Um1QYLEDzgvd1TIsCN6pTERitN\r\n" \
        "fTpwsOzKqOt93IPY7bwhAXoY/Ct0AdCC3Q65Vd7gDrKjT9Q3TnIPs8YPdVh1UwxX\r\n" \
        "sUPWOSBtiSrA53tAhO0zOw3/tCHkdT+OR5d3uRkCggEBAJQTYtlptzQNd0YiBQD9\r\n" \
        "xSZuUHiAddZNLoy16SDEIAkj8zCg2CU1LDTZ1xBAZdtgjjFLR5RdHaRZcd6rBo5V\r\n" \
        "1KtBBkbNF5p1sq5exYjJoch3RgywU5EHKm8dDJ0W75T3zhKy/tHmOSv10G8qFtso\r\n" \
        "oVHREY67+VuJERkp/qHMJDp4IqF6bwumRkFriKezb6O9nr6N5j5o447TISDilPtV\r\n" \
        "IILvQoB2vVv3hrR5HmG52dJ50xN57QP+OMJvmXeVQBQoo+vZaE+40T8bXTfjrH2O\r\n" \
        "b7a30hs5vko7dhkF1msKDtJiF2CqgsP904Z1Lc1QZK4ZXQA4TucBBMpcl2eHyxEx\r\n" \
        "Q08CggEAVLZyE0DT3vx295enQHNKfqHvxmC4NPOwXMsjyGz+4KZdyoaJAEMkO+2i\r\n" \
        "gFjHMj5nb+6hSUF+bFQamneUKCX0Fg3jUqfR9+iGcOLfGbvJuT8NGeN7u7bmjYq0\r\n" \
        "lmfsIsbDFgYAzZRiT6jvYVOGq8n3Yi2Ad1YQAAs+zSNyfdHaxrRYsLfO1RqIA4VG\r\n" \
        "T52DInXg+XfvM6iwOTtNSH+07b+yjc2/UVvX30RjWa2DzkCJxEsjx2FfBKus94Ij\r\n" \
        "Cff05LiNFPAwiuK2goRToO0IMAUY8DyHCev+6E8F7h+VgFTOnRrLZ4KraX6LoXdX\r\n" \
        "la1Tx7W/nKqETw/l3OPzsvoGn38ldg==\r\n" \
        "-----END PRIVATE KEY-----\r\n"

#endif /* IEEE8021X_SUPPORT */

#endif /* _WIFI_EAP_CONFIG_H_ */