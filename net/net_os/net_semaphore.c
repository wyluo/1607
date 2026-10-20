#include "net_semaphore.h"

/**
 * down - acquire the semaphore
 * @sem: the semaphore to be acquired
 *
 * Acquires the semaphore.  If no more tasks are allowed to acquire the
 * semaphore, calling this function will put the task to sleep until the
 * semaphore is released.
 *
 * Use of this function is deprecated, please use down_interruptible() or
 * down_killable() instead.
 */
void down(struct semaphore *sem)
{
	int ret;
	NET_ASSERT(sem->_osSemaphoreId);
	ret = osSemaphoreWait(sem->_osSemaphoreId, osWaitForever);
	if (ret <= 0) {
		printk(KERN_ERR, "semaphore %p lock fail.ret:%d\n", sem->_osSemaphoreId, ret);
	}
}

/**
 * down_trylock - try to acquire the semaphore, without waiting
 * @sem: the semaphore to be acquired
 *
 * Try to acquire the semaphore atomically.  Returns 0 if the semaphore has
 * been acquired successfully or 1 if it it cannot be acquired.
 *
 * NOTE: This return value is inverted from both spin_trylock and
 * mutex_trylock!  Be careful about this when converting code.
 *
 * Unlike mutex_trylock, this function can be used from interrupt context,
 * and the semaphore can be released by any task or interrupt.
 */
int down_trylock(struct semaphore *sem)
{
	NET_ASSERT(sem);
	if (osSemaphoreWait(sem->_osSemaphoreId, 0) > 0)
		return 0;
	else
		return 1;
}

/**
 * up - release the semaphore
 * @sem: the semaphore to release
 *
 * Release the semaphore.  Unlike mutexes, up() may be called from any
 * context and even by tasks which have never called down().
 */
void up(struct semaphore *sem)
{
	int ret;

	NET_ASSERT(sem);
	NET_ASSERT(sem->_osSemaphoreId);
	ret = osSemaphoreRelease(sem->_osSemaphoreId);
	if (ret != osOK) {
		printk(KERN_ERR, "semaphore %p unlock fail.ret,%d\n", sem->_osSemaphoreId, ret);
	}
}
