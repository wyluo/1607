#include "cmsis.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "hwtimer_list.h"
#include "audio_mbox.h"

static struct mbox_msg_t mbox_msg[MBOX_ID_QTY];

#define to_i2c_mbox()     (audio_mbox_get(MBOX_ID_I2C))
#define to_spi_mbox()     (audio_mbox_get(MBOX_ID_SPI))
#define to_i2c_mbox_msg() (&mbox_msg[MBOX_ID_I2C])
#define to_spi_mbox_msg() (&mbox_msg[MBOX_ID_SPI])


//////////////////////// SPI MBox Driver //////////////////////
void mbox_spi_init(bool init,
    void (*mbox_recv_cb)(struct mbox_msg_t *msg),
    void (*mbox_send_cb)(struct mbox_msg_t *msg))
{
}

int mbox_spi_read(struct mbox_msg_t *m)
{
    return 0;
}

int mbox_spi_write(struct mbox_msg_t *m)
{
    return 0;
}

void mbox_spi_run(void)
{
}

//////////////////////// I2C MBox Driver //////////////////////
typedef void (*mbox_cmd_callback_t)(struct mbox_msg_t *msg);

mbox_cmd_callback_t mbox_recv_msg_cb;
mbox_cmd_callback_t mbox_send_msg_cb;

#define MBOX_CMD_LOC_ADDR (0x20000000)

#define MBOX_MSG_CMD_CLR  (0xC0DE000C)
#define MBOX_MSG_DAT_CLR  (0xC0DE000D)
#define MBOX_MSG_STA_CLR  (0xC0DE000E)
#define MBOX_MSG_STA_WR   (0xC0DE000F)

void mbox_clear_cmd_memory(void)
{
    struct mbox_msg_t *pm = (struct mbox_msg_t *)MBOX_CMD_LOC_ADDR;

    pm->cmd    = MBOX_MSG_CMD_CLR;
    pm->data   = MBOX_MSG_DAT_CLR;
    pm->status = MBOX_MSG_STA_CLR;
}

int mbox_write_cmd_memory(struct mbox_msg_t *m)
{
    struct mbox_msg_t *pm = (struct mbox_msg_t *)MBOX_CMD_LOC_ADDR;

    pm->status = MBOX_MSG_STA_WR;
    pm->cmd    = m->cmd;
    pm->data   = m->data;

    return 1;
}

int mbox_read_cmd_memory(struct mbox_msg_t *m)
{
    int success = 0;
    struct mbox_msg_t *pm = (struct mbox_msg_t *)MBOX_CMD_LOC_ADDR;

    // writing cmd is ongoing
    if (pm->status == MBOX_MSG_STA_WR) {
        return 0;
    }

    // cmd is invalid
    if (pm->cmd == MBOX_MSG_CMD_CLR) {
        return 0;
    }

    if (pm->status != MBOX_MSG_STA_CLR) {
        *m  = *pm;
        success = 1;
        mbox_clear_cmd_memory();
    }
    return success;
}

void mbox_i2c_init(bool init,
    void (*mbox_recv_cb)(struct mbox_msg_t *msg),
    void (*mbox_send_cb)(struct mbox_msg_t *msg))
{
    struct audio_mbox_t *m = to_i2c_mbox();

    if (init) {
        mbox_clear_cmd_memory();
        mbox_recv_msg_cb = mbox_recv_cb;
        mbox_send_msg_cb = mbox_send_cb;
        m->cmd.run  = 1;
        m->cmd.recv = 1;
        m->cmd.send = 0;
    }
}

int mbox_i2c_read(struct mbox_msg_t *m)
{
    return -1;
}

int mbox_i2c_write(struct mbox_msg_t *m)
{
    struct mbox_msg_t *msg = to_i2c_mbox_msg();
    struct audio_mbox_t *mbox = to_i2c_mbox();

    *msg = *m;
    mbox->cmd.send = 1;
    return 0;
}

void mbox_i2c_run(void)
{
    struct audio_mbox_t *m = to_i2c_mbox();
    struct mbox_msg_t *msg = to_i2c_mbox_msg();
    int run  = m->cmd.run;
    int recv = m->cmd.recv;
    int send = m->cmd.send;
    int success = 0;

    if(run) {
        if (recv) {
            success = mbox_read_cmd_memory(msg);
            if (success) {
                if (mbox_recv_msg_cb) {
                    mbox_recv_msg_cb(msg);
                }
            }
        }
        if (send) {
            success = mbox_write_cmd_memory(msg);
            if (success) {
                if (mbox_send_msg_cb) {
                    mbox_send_msg_cb(msg);
                }
            }
            //clear send flag every time
            m->cmd.send = 0;
        }
    }
}

//////////////////////// MBox Interface //////////////////////
static struct audio_mbox_t aud_mbox[] = {
    {
        .id    = MBOX_ID_I2C,
        .msg   = &mbox_msg[MBOX_ID_I2C],
        .init  = mbox_i2c_init,
        .read  = mbox_i2c_read,
        .write = mbox_i2c_write,
        .run   = mbox_i2c_run,
    },
    {
        .id    = MBOX_ID_SPI,
        .msg   = &mbox_msg[MBOX_ID_SPI],
        .init  = mbox_spi_init,
        .read  = mbox_spi_read,
        .write = mbox_spi_write,
        .run   = mbox_spi_run,
    },
};

struct audio_mbox_t *audio_mbox_get(enum MBOX_ID id)
{
    return &aud_mbox[id];
}
