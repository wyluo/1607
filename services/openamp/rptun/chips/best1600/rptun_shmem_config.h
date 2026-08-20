#ifndef __RPTUN_SHMEM_CONFIG_H__
#define __RPTUN_SHMEM_CONFIG_H__

#ifdef __cplusplus
extern "C" {
#endif

int bes_shmem_setup_ipc_buffer(int role, uint32_t rsc_addr, uint32_t out_buf);

#ifdef __cplusplus
}
#endif
#endif /* __RPTUN_SHMEM_CONFIG_H__ */
