#ifndef _SINK_CHANNEL_TYPE_DEF_H_
#define _SINK_CHANNEL_TYPE_DEF_H_

typedef enum {
    SINK_CHANNEL_TYPE_UNKNOWN,
    SINK_CHANNEL_TYPE_LEFT,
    SINK_CHANNEL_TYPE_RIGHT,
    SINK_CHANNEL_TYPE_STEREO,
    SINK_CHANNEL_TYPE_MAX,
} SINK_CHANNEL_TYPE_E;

#define sink_channel_type_to_string(X) (            \
    ((X) == SINK_CHANNEL_TYPE_UNKNOWN)  ? "unknown" \
    : ((X) == SINK_CHANNEL_TYPE_LEFT)   ? "left"    \
    : ((X) == SINK_CHANNEL_TYPE_RIGHT)  ? "right"   \
    : ((X) == SINK_CHANNEL_TYPE_STEREO) ? "stereo"  \
                                        : "?")

#endif  // _SINK_CHANNEL_TYPE_DEF_H_
