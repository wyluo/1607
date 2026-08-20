/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <netdb.h>

extern struct hostent *lwip_gethostbyname(const char *name);
extern int lwip_gethostbyname_r(const char *name, struct hostent *ret, char *buf,
                size_t buflen, struct hostent **result, int *h_errnop);
extern void lwip_freeaddrinfo(struct addrinfo *ai);
extern int lwip_getaddrinfo(const char *nodename,
       const char *servname,
       const struct addrinfo *hints,
       struct addrinfo **res);

void sethostent (int __stay_open)
{

}

void endhostent (void)
{

}


struct hostent *gethostent (void)
{
    return NULL;
}

struct hostent *gethostbyaddr (const void *__addr, __socklen_t __len, int __type)
{
    return NULL;
}


struct hostent *gethostbyname (const char *__name)
{
    return lwip_gethostbyname(__name);
}


struct hostent *gethostbyname2 (const char *__name, int __af)
{
    return NULL;
}

int gethostent_r (struct hostent *__restrict __result_buf,
          char *__restrict __buf, size_t __buflen,
          struct hostent **__restrict __result,
          int *__restrict __h_errnop)
{
    return 0;
}


int gethostbyaddr_r (const void *__restrict __addr, __socklen_t __len,
             int __type,
             struct hostent *__restrict __result_buf,
             char *__restrict __buf, size_t __buflen,
             struct hostent **__restrict __result,
             int *__restrict __h_errnop)
{
    return 0;
}


int gethostbyname_r (const char *__restrict __name,
             struct hostent *__restrict __result_buf,
             char *__restrict __buf, size_t __buflen,
             struct hostent **__restrict __result,
             int *__restrict __h_errnop)
{
    return lwip_gethostbyname_r(__name, __result_buf, __buf, __buflen, __result, __h_errnop);
}


int gethostbyname2_r (const char *__restrict __name, int __af,
              struct hostent *__restrict __result_buf,
              char *__restrict __buf, size_t __buflen,
              struct hostent **__restrict __result,
              int *__restrict __h_errnop)
{
    return 0;
}

struct netent *getnetent (void)
{
    return NULL;
}


struct netent *getnetbyaddr (uint32_t __net, int __type)
{
    return NULL;
}


struct netent *getnetbyname (const char *__name)
{
    return NULL;
}

int getnetent_r (struct netent *__restrict __result_buf,
         char *__restrict __buf, size_t __buflen,
         struct netent **__restrict __result,
         int *__restrict __h_errnop)
{
    return 0;
}


int getnetbyaddr_r (uint32_t __net, int __type,
            struct netent *__restrict __result_buf,
            char *__restrict __buf, size_t __buflen,
            struct netent **__restrict __result,
            int *__restrict __h_errnop)
{
    return 0;
}


int getnetbyname_r (const char *__restrict __name,
            struct netent *__restrict __result_buf,
            char *__restrict __buf, size_t __buflen,
            struct netent **__restrict __result,
            int *__restrict __h_errnop)
{
    return 0;
}


void setservent (int __stay_open)
{

}


void endservent (void)
{

}


struct servent *getservent (void)
{
    return NULL;
}


struct servent *getservbyname (const char *__name, const char *__proto)
{
    return NULL;
}


struct servent *getservbyport (int __port, const char *__proto)
{
    return NULL;
}


int getaddrinfo (const char *__restrict __name,
         const char *__restrict __service,
         const struct addrinfo *__restrict __req,
         struct addrinfo **__restrict __pai)
{
    return lwip_getaddrinfo(__name, __service, __req, __pai);
}

void freeaddrinfo (struct addrinfo *__ai)
{
    lwip_freeaddrinfo(__ai);
}


const char *gai_strerror (int __ecode)
{
    return NULL;
}


int getnameinfo (const struct sockaddr *__restrict __sa,
         socklen_t __salen, char *__restrict __host,
         socklen_t __hostlen, char *__restrict __serv,
         socklen_t __servlen, int __flags)
{
    return 0;
}