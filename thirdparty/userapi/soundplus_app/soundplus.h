#ifndef __CSPOTTER_DEMO_H__
#define __CSPOTTER_DEMO_H__

#ifdef __cplusplus
extern "C" {
#endif

int cspotter_start(bool on,void *param);
int cspotter_start2mic(bool on,void *param);
int cspotter_start_stream(bool on,void *param);
int cspotter_status_change(bool on,void *param);

#ifdef __cplusplus
}
#endif

#endif
