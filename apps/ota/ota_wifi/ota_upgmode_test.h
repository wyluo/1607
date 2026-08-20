#ifndef __OTA_UPGMODE_TEST_H__
#define __OTA_UPGMODE_TEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#define OTA_MALLOC_BUF_SIZE        FLASH_BLOCK_SIZE_IN_BYTES
#define PARTITION_LENGTH           FLASH_SIZE/2

#define MAGIC_CHECK_ADDRESS0       0x1c
#define MAGIC_CHECK_ADDRESS1       0xec
#define MAGIC_CHECK_ADDRESS2       0x57
#define MAGIC_CHECK_ADDRESS3       0xbe

#define OTA_FIFO_SIZE           (32*1024)
#define PTHREAD_STACK_SIZE      (64*1024)
#define FLASH_BLOCK_SIZE        (32*1024)

#ifdef __cplusplus
}
#endif
#endif // __OTA_UPGMODE_TEST_H__
