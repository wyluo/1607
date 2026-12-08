#ifndef __NET_LINK_MGR_H
#define __NET_LINK_MGR_H

#include "cmsis_os.h"
#include "net_atomic.h"
#include "net_bitops.h"

#define NET_LINK_CLOSE_POS        31
#define NET_LINK_CLOSE            BIT(NET_LINK_CLOSE_POS)
#define NET_LINK_MSG_PENDING_MASK (NET_LINK_CLOSE - 0x1U)

#define NET_LINK_MGR_CLOSED_INITIALIZER { .status.v = NET_LINK_CLOSE, }
#define NET_LINK_MGR_SET_CLOSED(mgr)    ((mgr)->status.v = NET_LINK_CLOSE)

/**
 * struct net_link_mgr - Net link manager instance.
 *
 * Maintains the pending message count and a close flag in an atomic 32-bit
 * word (status). Bit 31 is the close flag (see NET_LINK_CLOSE_POS), and the
 * lower 31 bits hold the number of pending messages. The count is guarded
 * against overflow by atomic_inc_if_less() in net_link_add_msg(). A semaphore
 * is used to wake up the thread that waits for all pending messages to finish.
 *
 * @status: Status word. Bit 31 (NET_LINK_CLOSE) is the close flag,
 * the lower 31 bits hold the pending message count.
 * @a: Atomic access handle, used for atomic read-modify-write on the status word.
 * @v: Plain status word handle, used for bitwise operations and static initialization.
 * @sema: Semaphore used to wake up the thread blocked in net_link_wait_msg_end()
 * once the link is closed and all pending messages have finished.
 */
struct net_link_mgr {
    union {
        atomic32_t a;
        uint32_t v;
    } status;
    osSemaphoreId_t sema;
};

/**
 * net_link_del_msg - Decrease the pending message count on a specific link.
 *
 * Must be called when a message has finished being handled. When the last
 * pending message is removed and the link has been set to close, the internal
 * semaphore is released to wake up the thread waiting in net_link_wait_msg_end().
 *
 * @link_mgr: Pointer to the link manager instance.
 */
static inline
void net_link_del_msg(struct net_link_mgr *link_mgr)
{
    uint32_t val = (uint32_t)atomic_sub_return(1, &link_mgr->status.a);

    if (val == NET_LINK_CLOSE && link_mgr->sema)
        osSemaphoreRelease(link_mgr->sema);
}

/**
 * net_link_add_msg - Increase the pending message count on a specific link.
 *
 * Must be called before sending/handling a message. The count is increased
 * atomically only when it is safe to do so: the link has not been set to close
 * and the pending message count has not reached its upper limit
 * (NET_LINK_MSG_PENDING_MASK). Otherwise the count is left unchanged and false
 * is returned, so that no new message will be accepted once the close has been
 * requested.
 *
 * @link_mgr: Pointer to the link manager instance.
 *
 * Return: true if the message is accepted; false if the link is closing or
 * already closed, or the pending message count has reached its limit, and the
 * message should be dropped.
 */
static inline
bool net_link_add_msg(struct net_link_mgr *link_mgr)
{
    return atomic_inc_if_less(&link_mgr->status.a, NET_LINK_MSG_PENDING_MASK);
}

/**
 * net_link_set_close - Set the close flag on a specific link.
 *
 * After the close flag is set, subsequent calls to net_link_add_msg() will
 * fail, so that no new message is accepted. Messages that are already pending
 * can still finish normally.
 *
 * @link_mgr: Pointer to the link manager instance.
 */
static inline
void net_link_set_close(struct net_link_mgr *link_mgr)
{
    set_bit(NET_LINK_CLOSE_POS, &link_mgr->status.v);
}

/**
 * net_link_check_close - Check whether the link has been set to close.
 *
 * @link_mgr: Pointer to the link manager instance.
 *
 * Return: true if the link is closing or already closed; false otherwise.
 */
static inline
bool net_link_check_close(struct net_link_mgr *link_mgr)
{
    return !!(((uint32_t)atomic_read(&link_mgr->status.a)) & NET_LINK_CLOSE);
}

/**
 * net_link_check_idle - Check whether the link has no pending message.
 *
 * Only tests the pending message count and ignores the close flag; callers
 * that need the close state must also use net_link_check_close().
 *
 * @link_mgr: Pointer to the link manager instance.
 *
 * Return: true if no message is pending; false otherwise.
 */
static inline
bool net_link_check_idle(struct net_link_mgr *link_mgr)
{
    return !(((uint32_t)atomic_read(&link_mgr->status.a)) & NET_LINK_MSG_PENDING_MASK);
}

/**
 * net_link_wait_msg_end - Wait until all pending messages are done.
 *
 * This is used in the de-initialization flow to make sure no message is still
 * in use before the link manager is de-initialized. It blocks until every
 * pending message has been removed by net_link_del_msg().
 *
 * @link_mgr: Pointer to the link manager instance.
 */
static inline
void net_link_wait_msg_end(struct net_link_mgr *link_mgr)
{
    while (((uint32_t)atomic_read(&link_mgr->status.a)) & NET_LINK_MSG_PENDING_MASK) {
        osSemaphoreAcquire(link_mgr->sema, osWaitForever);
    }
}

/**
 * net_link_mgr_start - Start the link manager.
 *
 * Clears the status word: resets the pending message count to 0 and clears the
 * close flag, so that new messages can be accepted again. Must be called after
 * net_link_mgr_init() and before the link manager is used.
 *
 * @link_mgr: Pointer to the link manager instance.
 */
static inline
void net_link_mgr_start(struct net_link_mgr *link_mgr)
{
    atomic_set(&link_mgr->status.a, 0);
}

/**
 * net_link_mgr_stop - Stop the link manager.
 *
 * Sets the close flag and waits until all pending messages have been handled.
 * After this returns, no message is pending anymore, so it is safe to call
 * net_link_mgr_deinit().
 *
 * @link_mgr: Pointer to the link manager instance.
 */
static inline
void net_link_mgr_stop(struct net_link_mgr *link_mgr)
{
    net_link_set_close(link_mgr);
    net_link_wait_msg_end(link_mgr);
}

/**
 * net_link_mgr_init - Initialize the link manager.
 *
 * Creates the internal semaphore used to wait for pending messages to finish.
 * The status word is not touched here; it is initialized by
 * net_link_mgr_start(). Must be called before the link manager is used.
 *
 * @link_mgr: Pointer to the link manager instance.
 *
 * Return: 0 on success; -1 if the internal semaphore could not be created.
 */
static inline
int net_link_mgr_init(struct net_link_mgr *link_mgr)
{
    if (!link_mgr->sema) {
        link_mgr->sema = osSemaphoreNew(1, 0, NULL);
        if (!link_mgr->sema)
            return -1;
    }

    return 0;
}

/**
 * net_link_mgr_deinit - De-initialize the link manager.
 *
 * Deletes the internal semaphore. Must be called only after
 * net_link_wait_msg_end() has returned, i.e. when there is no pending message
 * and no one is using the link manager anymore.
 *
 * @link_mgr: Pointer to the link manager instance.
 */
static inline
void net_link_mgr_deinit(struct net_link_mgr *link_mgr)
{
    if (link_mgr->sema) {
        osSemaphoreDelete(link_mgr->sema);
        link_mgr->sema = NULL;
    }
}

#endif /* __NET_LINK_MGR_H */
