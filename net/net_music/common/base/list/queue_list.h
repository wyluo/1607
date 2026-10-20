#ifndef _QUEUE_LIST_H
#define _QUEUE_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define ElementType void*
#define BQ_NAME_MAX (32)

typedef struct QNode {
    ElementType Element;
    struct QNode* Next;
} QNode;

typedef struct Queue_t {
    QNode* Head;
    QNode* Tail;
} Queue_t;

typedef Queue_t* PtrToQueue;
typedef PtrToQueue Queue;

typedef struct {
    unsigned char* pkg_buffer;
    unsigned int pkg_length;
} buff_queue_pkg_t;

typedef struct {
    char name[BQ_NAME_MAX];
    void* mutex;
    Queue queue;
} buff_queue_t;

int IsEmpty( Queue Q );
Queue CreateQueue( void );
void DisposeQueue( Queue Q );
void MakeEmpty( Queue Q );
int Enqueue( ElementType X, Queue Q );
ElementType Front( Queue Q );
void Dequeue( Queue Q );
ElementType FrontAndDequeue( Queue Q );
int QueueLen( Queue Q );
void QueueShowAll(char* title, Queue Q );

#define Error( Str )        FatalError( Str )
#define FatalError( Str )   printf("%s\n", Str )

buff_queue_t* buff_queue_open(const char *name);
void buff_queue_close(buff_queue_t* bq);
int buff_queue_len(buff_queue_t* bq);
int buff_queue_push(buff_queue_t* bq, void* buffer, int len);
int buff_queue_front_and_dequeue(buff_queue_t* bq, uint8_t **buffer, uint32_t *length);
int buff_queue_front_peek(buff_queue_t* bq, const uint8_t **buffer, uint32_t *length);
int buff_queue_flush(buff_queue_t* bq);
typedef void (*list_iter_cb)(void *data, int len, void* user_data);
void buff_queue_foreach(buff_queue_t* bq, list_iter_cb callback, void *user_data);
int buffer_queue_is_empty(buff_queue_t* bq);
void buffer_queue_free_pkg(void* pkg_buffer);

#ifdef __cplusplus
};
#endif

#endif /* _QUEUE_LIST_H */
