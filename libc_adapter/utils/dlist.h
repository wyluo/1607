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

/* Doubly linked list */

#ifndef DLIST_H
#define DLIST_H


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /* __cplusplus */
#endif /* __cplusplus */

typedef struct _DL {
    struct _DL *_P; /* prev node */
    struct _DL *_N; /* next node */
} DL;

static inline void DL_INIT (DL *NODE)
{
    (NODE)->_N = (NODE);
    (NODE)->_P = (NODE);
}

static inline void DL_INSERT_NODE (DL *HEAD, DL *NODE)
{
    (NODE)->_N = (HEAD)->_N;
    (NODE)->_P = (HEAD);
    (HEAD)->_N->_P = (NODE);
    (HEAD)->_N = (NODE);
}

#define DL_ADD_TAIL(HEAD, NODE) DL_INSERT_NODE(HEAD->_P, NODE)

static inline void DL_DEL (DL *NODE)
{
    (NODE)->_N->_P = (NODE)->_P;
    (NODE)->_P->_N = (NODE)->_N;
    (NODE)->_N = (NULL);
    (NODE)->_P = (NULL);
}

#define DL_ISEMPTY(NODE) (  \
    (NODE->_N == NODE ? 1 : 0))

#define DL_OFFSET_OF(TYPE, MEMBER) ((size_t)&(((TYPE *)0)->MEMBER))
 
#define DL_NODE_ENTRY(NODE, TYPE, MEMBER) \
    ((TYPE *)(void *)((char *)(NODE) - DL_OFFSET_OF(TYPE, MEMBER)))

#define DL_FOREACH_NODE_ENTRY(ITEM, HEAD, TYPE, MEMBER) \
    for ((ITEM) = DL_NODE_ENTRY((HEAD)->_N, TYPE, MEMBER); \
        &((ITEM)->MEMBER) != (HEAD); \
        (ITEM) = DL_NODE_ENTRY((ITEM)->MEMBER._N, TYPE, MEMBER))

#ifdef __cplusplus
#if __cplusplus
}
#endif /* __cplusplus */
#endif /* __cplusplus */

#endif /* DLIST_H */
