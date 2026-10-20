#include "check_mem.h"
#include "debug.h"
#include "time_utils.h"
#include "websvr_monitor_priv.h"

void websvr_monitor_system(websvr_monitor_ctx_t* ctx, int check_rate_ms) {
    CHECK_RET_RETURN_NULL(!ctx, "!ctx");
    CHECK_RET_RETURN_NULL(check_rate_ms <= 0, "check_rate_ms invalid");

    uint32_t now = time_utils_now_ms();
    if (ctx->monitor_system.last_check_time == 0) { ctx->monitor_system.last_check_time = now; }
    if (now - ctx->monitor_system.last_check_time < check_rate_ms) { return; }
    ctx->monitor_system.last_check_time = now;

    uint32_t mem_pool_size = 0;
    uint32_t used_size = 0;
    if (memcheck_get_sys_pool_size(&mem_pool_size) != -1 && memcheck_get_sys_used_size(&used_size) != -1) {
        CHECK_RET_RETURN_NULL(mem_pool_size == 0 || used_size == 0, "mem size invalid");
        dprt("|%ds|mem used 0x%-8X total 0x%-8X [%.2lf%%]",
             check_rate_ms / 1000, used_size, mem_pool_size, ((double)used_size / (double)mem_pool_size) * 100);
    }
}
