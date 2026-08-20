#ifndef _EVENT_LISTENER_H_
#define _EVENT_LISTENER_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    EVENT_MEDIA_INFO,
    EVENT_COMPLETE,
    EVENT_ERROR_SRC
} EVENT;

typedef int (*on_event_t)(void* handle, EVENT event, void* bufffer, int len);

typedef struct {
    on_event_t on_event;
    void* param;
} event_listener_t;



#ifdef __cplusplus
}
#endif


#endif /* _EVENT_LISTENER_H_ */
