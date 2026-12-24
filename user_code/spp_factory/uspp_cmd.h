/* SPP factory protocol, command layer. Plain C, no SDK dependency (also built on the host).
 * The hardware / SDK side is behind uspp_ops_t, implemented in uspp_port.cpp.
 */
#ifndef __USPP_CMD_H__
#define __USPP_CMD_H__

#include "uspp_frame.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    USPP_OK = 0x00,
    USPP_ERR_CMD = 0x01,
    USPP_ERR_LEN = 0x02,
    USPP_ERR_PARAM = 0x03,
    USPP_ERR_BUSY = 0x04,
    USPP_ERR_FAIL = 0x05,
    USPP_ERR_UNSUPPORTED = 0x06,
    USPP_ERR_SIDE = 0x09,
} uspp_status_t;

enum {
    USPP_CMD_GET_INFO = 0x0001,
    USPP_CMD_GET_PROP = 0x0101,
    USPP_CMD_SET_PROP = 0x0102,
    USPP_CMD_REBOOT = 0x0201,
    USPP_CMD_POWER_OFF = 0x0202,
    USPP_CMD_FACTORY_RESET = 0x0203,
    USPP_CMD_SHIP_MODE = 0x0204,
};

enum {
    USPP_PROP_BATTERY = 0x01,
    USPP_PROP_TEST_MODE = 0x80,
    USPP_PROP_BT_ADDR = 0x81,
    USPP_PROP_NTC = 0x82,               // TBD
    USPP_PROP_KEY_LIMIT = 0x83,
    USPP_PROP_MIC_PATH = 0x84,
    USPP_PROP_COLOR = 0x85,             // TBD
    USPP_PROP_LICENSE_KEY = 0x86,       // TBD
    USPP_PROP_LICENSE_STATE = 0x87,
    USPP_PROP_SN = 0x88,
    USPP_PROP_DC_CALIB = 0x89,
    USPP_PROP_FACTORY_MODE = 0x8A,
    USPP_PROP_CAP_CLEAR = 0x8B,
    USPP_PROP_CAP_DIFF = 0x8C,
    USPP_PROP_EQ_BYPASS = 0x8D,
    USPP_PROP_TX_ALGO_BYPASS = 0x8E,
    USPP_PROP_PWR_KEY_TEST = 0x8F,
};

enum {
    USPP_TEST_MODE_NON_SIGNALING = 0x01,
    USPP_TEST_MODE_DUT = 0x02,
    USPP_TEST_MODE_FREEMAN = 0x03,
    USPP_TEST_MODE_SINGLE_LINE_DLD = 0x04,
};

// Runs about 300 ms after the reply was sent
typedef enum {
    USPP_ACT_NONE = 0,
    USPP_ACT_REBOOT,
    USPP_ACT_POWER_OFF,
    USPP_ACT_SHIP_MODE,
    USPP_ACT_EXIT_FACTORY,              // FACTORY_RESET scope 2
    USPP_ACT_DC_CALIB,
    USPP_ACT_NON_SIGNALING,
    USPP_ACT_DUT,
    USPP_ACT_FREEMAN,
    USPP_ACT_SINGLE_LINE_DLD,
} uspp_action_t;

#define USPP_SIDE_LEFT          0
#define USPP_SIDE_RIGHT         1
#define USPP_SIDE_UNKNOWN       2

#define USPP_BUILD_DATE_LEN     20
#define USPP_NAME_MAX           32
#define USPP_PROP_VALUE_MAX     64

typedef struct {
    uint8_t (*side)(void);
    bool (*busy)(void);                 // call or OTA ongoing
    void (*fw_version)(uint8_t ver[4]);
    void (*build_date)(char date[USPP_BUILD_DATE_LEN]);
    void (*bt_addr)(uint8_t addr[6]);   // low byte first
    const char *(*bt_name)(void);
    void (*factory_mode)(bool enter);
    // Returns the value length, 0: not supported. out holds USPP_PROP_VALUE_MAX bytes.
    uint8_t (*prop_get)(uint8_t id, uint8_t *out);
    // Only for ids the command layer accepts; len and value range are already checked
    uspp_status_t (*prop_set)(uint8_t id, const uint8_t *value, uint8_t len);
    bool (*test_mode_supported)(uint8_t mode);
    void (*schedule)(uspp_action_t act);
} uspp_ops_t;

void uspp_cmd_init(const uspp_ops_t *ops);
// Handle one frame and build the reply in tx (USPP_MAX_FRAME bytes). Returns the reply length, 0: no reply.
uint32_t uspp_cmd_handle(const uspp_frame_t *req, uint8_t *tx);
bool uspp_factory_mode_is_on(void);

#ifdef __cplusplus
}
#endif

#endif
