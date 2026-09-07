/*
 * test_backtrace.c
 *
 *  Created on: 2021.07.29
 *      Author: DELL
 */

#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include <stdbool.h>
#include <stdio.h>
#include "test.h"
#include "hal_iomux.h"
#include "hal_cmu.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_chipid.h"
#include "hal_codec.h"
#include "hal_location.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"
//
#include "hal_ipc_rmt_trace_sender.h"
#include "reg_uart.h"
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>
#include "plat_types.h"
#include "cmsis_nvic.h"

#define CRASH_BUF_SIZE                  128
#define CRASH_BUF_ATTR                  ALIGNED(4) USED

#ifndef TRACE_STACK_DUMP_PREV_WORD
#define TRACE_STACK_DUMP_PREV_WORD      16
#endif

#ifndef TRACE_STACK_DUMP_WORD
#define TRACE_STACK_DUMP_WORD           32
#endif

#ifndef TRACE_BACKTRACE_NUM
#define TRACE_BACKTRACE_NUM             20
#endif

#ifndef TRACE_BACKTRACE_SEARCH_WORD
#define TRACE_BACKTRACE_SEARCH_WORD     1024
#endif

#define STACK_DUMP_CNT_PER_LEN          4
#define STACK_DUMP_CNT_PREV             ((TRACE_STACK_DUMP_PREV_WORD + STACK_DUMP_CNT_PER_LEN - 1) / STACK_DUMP_CNT_PER_LEN * STACK_DUMP_CNT_PER_LEN)
#define STACK_DUMP_CNT                  ((TRACE_STACK_DUMP_WORD + STACK_DUMP_CNT_PER_LEN - 1) / STACK_DUMP_CNT_PER_LEN * STACK_DUMP_CNT_PER_LEN)

#define ASSERT_STACK_ARG_WORD           8
#define ASSERT_STACK_RESERVED           (STACK_DUMP_CNT_PREV + ASSERT_STACK_ARG_WORD)

#define TRACE_FLUSH_TIMEOUT             MS_TO_TICKS(2000)

#define TRACE_NEAR_FULL_THRESH          200

#ifdef TRACE_CRLF
#define NEW_LINE_STR                    "\r\n"
#else
#define NEW_LINE_STR                    "\n"
#endif

#define HAL_TRACE_ASSERT_ID             0xBE57AAAA
#define HAL_TRACE_EXCEPTION_ID          0xBE57EEEE

#define TRACE_BUF_LOC                   SYNC_FLAGS_LOC

#ifdef RTOS
#include "xtensa_api.h"
extern void xt_unhandled_exception(XtExcFrame *frame);
extern xt_exc_handler xt_exception_table[XCHAL_EXCCAUSE_NUM];
extern xt_handler xt_set_interrupt_handler(uint32_t n, xt_handler f, void * arg);
#endif
//
extern uint32_t xtregs[128];
extern void xt_trace_exception_handler(void *arg);
/*  Assembly-level default handler for unhandled exceptions. */
extern void xtos_unhandled_exception(void *arg);
extern xtos_handler xtos_c_handler_table[XCHAL_EXCCAUSE_NUM];
extern xtos_handler xtos_exc_handler_table[XCHAL_EXCCAUSE_NUM];
//
extern void hal_trace_force_continue(void);
extern void hal_trace_output_linefeed(void);
extern void hal_trace_print_stack(uint32_t addr);
extern void hal_trace_print_common_registers(const uint32_t *regs);
extern void NORETURN hal_trace_crash_end(void);
extern inline int hal_trace_format_va(uint32_t attr, char *buf, unsigned int size, const char *fmt, va_list ap);
extern void hal_trace_print_special_stack_registers(uint32_t msp, uint32_t psp);
//
void NORETURN xt_trace_assert_dump(ASSERT_DUMP_ARGS);
//
#define XT_ASSERT(cond, str, ...)      { if (!(cond)) { xt_trace_assert_dump(str, ##__VA_ARGS__); } }
#define XT_ASSERT_DUMP_ARGS            const char *fmt, ...
#define XT_ASSERT_FMT_ARG_IDX          1

//static XtExcFrame info;
bool crash_occurs[2];

CRASH_BUF_ATTR char crash_buf[CRASH_BUF_SIZE];

struct XT_EXCEPTION_INFO_T {
    uint32_t id;
    uint32_t cpu_id;
    const uint32_t *reg;

    uint32_t sp;
    uint32_t pc;
    uint32_t ps;
    uint32_t exccause;
    uint32_t ps_intlevel;
    uint32_t ps_excm;
    uint32_t ps_um;
    uint32_t ps_ring;
    uint32_t ps_owb;
    uint32_t ps_callinc;
    uint32_t ps_woe;
    uint32_t sar;

#if XCHAL_HAVE_LOOPS
    uint32_t lcount;
    uint32_t lbeg;
    uint32_t lend;
#endif

#if XCHAL_HAVE_MAC16
    uint32_t acclo;
    uint32_t acchi;
    uint32_t mr[4];
#endif

};

struct XT_ASSERT_INFO_T {
    uint32_t ID;
    uint32_t CPU_ID;
    const char *FILE;
    const char *FUNC;
    uint32_t LINE;
    const char *FMT;
    uint32_t R[16];
    uint32_t PC;
    uint32_t PS;
    uint32_t SP;
    uint32_t SAR;
};

static void xt_fill_exception_info(struct XT_EXCEPTION_INFO_T *info, const uint32_t *regs, const XtExcFrame *pef)
{
    info->id = 0xBE57EEEE;
    info->cpu_id = xthal_get_prid();
    info->reg = regs;
    info->sp = regs[0];
    info->pc = pef->pc;
    info->ps = pef->ps;
    info->exccause = pef->exccause;
    info->ps_intlevel = (pef->ps & PS_INTLEVEL_MASK) >> PS_INTLEVEL_SHIFT;
    info->ps_excm = (pef->ps & PS_EXCM_MASK) >> PS_EXCM;
    info->ps_um = (pef->ps & PS_UM_MASK) >> PS_UM_SHIFT;
    info->ps_ring = (pef->ps & PS_RING_MASK) >> PS_RING_SHIFT;
    info->ps_owb= (pef->ps & PS_OWB_MASK) >> PS_OWB_SHIFT;
    info->ps_callinc = (pef->ps & PS_CALLINC_MASK) >> PS_CALLINC_SHIFT;
    info->ps_woe = (pef->ps & PS_WOE_MASK) >> PS_WOE_SHIFT;
    info->sar = pef->sar;

#if XCHAL_HAVE_LOOPS
    info->lcount = pef->lcount;
    info->lbeg = pef->lbeg;
    info->lend = pef->lend;
#endif

#if XCHAL_HAVE_MAC16
    info->acclo = pef->acclo;
    info->acchi = pef->acchi;
    info->mr[0] = pef->mr[0];
    info->mr[1] = pef->mr[1];
    info->mr[2] = pef->mr[2];
    info->mr[3] = pef->mr[3];
#endif
}

static int xt_trace_print_time(enum TR_LEVEL_T level, enum TR_MODULE_T module, char *buf, unsigned int size)
{
#ifdef TRACE_TIME_STAMP
#ifdef CONFIG_SMP
#define PRINT_CPU_ID
#else
#define PRINT_MODE_LEVEL
#endif
#ifdef PRINT_MODE_LEVEL
    static const char level_ch[] = { 'C', 'E', 'W', 'N', 'I', 'D', 'V', '-', };
    const char *mod_name;
    int i;
#endif
    char ctx[10];
    int len;

#ifdef CRASH_DUMP_ENABLE
    if (crash_handling) {
        return 0;
    }
#endif

    if (0) {
#if defined(CP_TRACE_ENABLE) && !defined(CONFIG_SMP)
    } else if (get_cpu_id()) {
        ctx[0] = ' ';
        ctx[1] = 'C';
        ctx[2] = 'P';
        ctx[3] = '\0';
#endif
    } else if (in_isr()) {
        len = snprintf(ctx, sizeof(ctx), "%2d", (int8_t)NVIC_GetCurrentActiveIRQ());
        if (len + 1 < ARRAY_SIZE(ctx)) {
            ctx[len] = 'E';
            ctx[len + 1] = '\0';
        } else {
            ctx[ARRAY_SIZE(ctx) - 2] = '.';
            ctx[ARRAY_SIZE(ctx) - 1] = '\0';
        }
    } else {
#ifdef RTOS
        //snprintf(ctx, sizeof(ctx), "%3d", osGetThreadIntId());
        snprintf(ctx, sizeof(ctx), "%3d", 0);
#else
        ctx[0] = ' ';
        ctx[1] = ' ';
        ctx[2] = '0';
        ctx[3] = '\0';
#endif
    }
    ctx[ARRAY_SIZE(ctx) - 1] = '\0';
    len = 0;
    len += snprintf(&buf[len], size - len, "%9u/", (unsigned)__SLIM_TICKS_TO_MS(hal_sys_timer_get()));
#ifdef PRINT_MODE_LEVEL
    if (size > len + 2) {
        buf[len++] = level_ch[level];
        buf[len++] = '/';
    }
    if (size > len + 7) {
        mod_name = hal_trace_get_log_module_desc(module);
        if (mod_name) {
            for (i = 0; i < 6; i++) {
                if (mod_name[i] == '\0') {
                    break;
                }
                buf[len++] = mod_name[i];
            }
        } else {
            buf[len++] = 'M';
            i = hal_trace_print_unsigned(&buf[len], 5, module);
            len += i;
            i++;
        }
        for (; i < 6; i++) {
            buf[len++] = ' ';
        }
        buf[len++] = '/';
    }
#endif
#ifdef PRINT_CPU_ID
    len += snprintf(&buf[len], 6, "cpu%d/", get_cpu_id());
#endif
#ifdef TRACE_GLOBAL_TAG
    if (gbl_tag_cb) {
#if defined(CP_TRACE_ENABLE) && !defined(CONFIG_SMP)
        if (get_cpu_id() == 0)
#endif
        {
            len += gbl_tag_cb(&buf[len], size - len);
        }
    }
#endif
    len += snprintf(&buf[len], size - len, "%s | ", ctx);
    return len;
#else // !TRACE_TIME_STAMP
    return 0;
#endif // !TRACE_TIME_STAMP
}

static void hal_trace_print_fault_info_xt(const struct XT_EXCEPTION_INFO_T *info)
{
    const uint32_t *regs;
    int len = 0;
    //uint32_t val;

    regs = info->reg;

    len = snprintf(crash_buf, sizeof(crash_buf), "PC =%08X", (unsigned)info->pc);

#if 0
    val = __get_IPSR();
    if (val == 0) {
        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, ", ThreadMode");
    } else {
        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, ", ExceptionNumber=D'%d", (int)val - 16);
    }
    len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, ", EXC_RETURN=%08X" NEW_LINE_STR, regs[0]);
#endif
    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_print_common_registers(regs);

    hal_trace_output_linefeed();

    len = snprintf(crash_buf, sizeof(crash_buf), "(INTLEVEL   =%02X, EXCM   =%02X, UM   =%02X, RING   =%02X",
        (unsigned)info->ps_intlevel, (unsigned)info->ps_excm, (unsigned)info->ps_um, (unsigned)info->ps_ring);
    hal_trace_output((unsigned char *)crash_buf, len);

    hal_trace_output_linefeed();

    len = snprintf(crash_buf, sizeof(crash_buf), "OWB   =%02X, CALLINC   =%02X, WOE   =%02X, ) = PS  =%08X" NEW_LINE_STR,
        (unsigned)info->ps_owb, (unsigned)info->ps_callinc, (unsigned)info->ps_woe, (unsigned)info->ps);

    len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, "EXCVADDR  =%08X, EXCSAV1  =%08X, ",
        (unsigned)regs[16], (unsigned)regs[17]);

    //len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, "SAR  =%08X" NEW_LINE_STR,(unsigned)info->sar);
    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_flush_buffer();


    len = snprintf(crash_buf, sizeof(crash_buf), "SAR  =%08X, CAUSE =%08X" NEW_LINE_STR,(unsigned)info->sar, (unsigned)info->exccause);
    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();
    hal_trace_output_linefeed();
    hal_trace_flush_buffer();

    len = snprintf(crash_buf, sizeof(crash_buf), "FaultInfo    :");
    switch(info->exccause){
        case 1:
        case 4:
        case 5:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (no error)");
            break;
        case 0:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (IllegalInstruction)");
            break;
        case 2:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstructionFetchError)");
            break;
        case 3:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStoreError)");
            break;
        case 6:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (IntegerDivideByZero)");
            break;
        case 7:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Speculation)");
            break;
        case 8:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Privileged)");
            break;
        case 9:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Unaligned)");
            break;
        case 10:
        case 11:
        case 19:
        case 21:
        case 22:
        case 23:
        case 27:
        case 30:
        case 31:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (reserved for Tensilica)");
            break;
        case 12:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF data error on fetch)");
            break;
        case 13:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF data error on ld/st)");
            break;
        case 14:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF address error on fetch)");
            break;
        case 15:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF address error on ld/st)");
            break;
        case 16:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstTLBMiss)");
            break;
        case 17:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstTLBMultiHit)");
            break;
        case 18:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstFetchPrivilege)");
            break;
        case 20:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstFetchProhibited)");
            break;
        case 24:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStoreTLBMiss)");
            break;
        case 25:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStoreTLBMultiHit)");
            break;
        case 26:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStorePrivilege)");
            break;
        case 28:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadProhibited)");
            break;
        case 29:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (StoreProhibited)");
            break;
        default:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Unknown err)");
            break;
    }

    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();

    if ((info->exccause) == 1) {
        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (syscall)");
    } else {
        if (info->exccause & (1 << 0)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (MemFault)");
        }
        if (info->exccause & (1 << 1)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (BusFault)");
        }
        if (info->exccause & (1 << 3)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (UsageFault)");
        }
        if (info->exccause & (1 << 8)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Monitor)");
        }
    }
    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();

#if 0
    len = snprintf(crash_buf, sizeof(crash_buf), "DebugEvent   :");
    if (info->DFSR == 0) {
        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (None)");
    } else {
        if (info->DFSR & (1 << 0)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Halted)");
        }
        if (info->DFSR & (1 << 2)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Data Watchpoint Match)");
        }
        /*scan the all dwt functions*/
        volatiSPle uint32_t *func = &DWT->FUNCTION0;
        uint32_t func_num = (DWT->CTRL >> 28) & 0xf;

        for (int i = 0; i < func_num; i++) {
            if (*func & DWT_FUNCTION_MATCHED_Msk) {
                len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Function %d matched)", i);
            }
            func += 4;
        }
    }

    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();
#endif
}

void hal_trace_print_fault_info(const struct XT_EXCEPTION_INFO_T *info)
{
    hal_trace_print_fault_info_xt(info);
}

void xt_trace_exception_dump(void *p_stack, void *cause)
{
    struct XT_EXCEPTION_INFO_T info;

    //uint32_t excnum = (uint32_t) cause;

    XtExcFrame *ef = (XtExcFrame *)p_stack;

    xt_fill_exception_info(&info, xtregs, ef);

    //*(volatile uint32_t *)RAM_BASE = (uint32_t)&info;

#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))

    static const char title[] = NEW_LINE_STR "### EXCEPTION ###" NEW_LINE_STR;

    int len;

    // Continue the trace
    hal_trace_force_continue();

    hal_trace_flush_buffer();

    //hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);

    len = xt_trace_print_time(TR_LEVEL_CRITICAL, TR_MODULE_NONE, &crash_buf[0], sizeof(crash_buf));

    if (len > 0) {
        hal_trace_output_linefeed();
        hal_trace_output((unsigned char *)crash_buf, len);
    }
    hal_trace_output((unsigned char *)title, sizeof(title) - 1);

    hal_trace_print_fault_info(&info);

    hal_trace_flush_buffer();

    hal_trace_print_stack(xtregs[1]);

    hal_trace_print_backtrace(xtregs[1], TRACE_BACKTRACE_SEARCH_WORD, TRACE_BACKTRACE_NUM);

    hal_trace_output_linefeed();

    hal_trace_flush_buffer();


#endif // DEBUG || REL_TRACE_ENABLE

    hal_trace_crash_end();
}

int xt_exception_handle_init(void)
{
#ifdef RTOS
    xt_exc_handler ret;
#else
    int ret;
#endif
    int i;

    for(i = 0; i<XCHAL_EXCCAUSE_NUM; i++){
#ifndef RTOS
        if(xtos_exc_handler_table[i] != &xtos_unhandled_exception)
            continue;

        ret = xtos_set_exception_handler(i, (xtos_handler)xt_trace_exception_handler, NULL);
#else
        if(xt_exception_table[i] != &xt_unhandled_exception)
            continue;

        ret = xt_set_exception_handler(i, (xt_exc_handler)xt_trace_exception_handler);
#endif

        if(ret != 0)
            return -1;
    }

    return 0;
}

__STATIC_FORCEINLINE uint32_t get_cpu_id_tag(void)
{
    uint32_t cpu_id;
#ifdef CP_TRACE_ENABLE
    cpu_id = get_cpu_id();
#elif defined(__ARM_ARCH_ISA_ARM)
    cpu_id = 0xAAAA0000 | (get_cpu_id() & 0xFFFF);
#else
    cpu_id = 0;
#endif
    return cpu_id;
}


static inline int xt_trace_format_va(uint32_t attr, char *buf, unsigned int size, const char *fmt, va_list ap)
{
    int len;

    len = vsnprintf(&buf[0], size, fmt, ap);
    if (len < 0) {
        len = 0;
    } else if (len >= size) {
        len = (size > 1) ? (size - 1) : 0;
    }
    if ((attr & TR_ATTR_NO_LF) == 0) {
#ifdef TRACE_CRLF
        if (size < 2) {
            len = 0;
        } else if (len + 2 > size && size >= 2) {
            len = size - 2;
        }
        if (len + 2 <= size) {
            buf[len++] = '\r';
            buf[len++] = '\n';
        }
#else
        if (len + 1 > size && size >= 1) {
            len = size - 1;
        }
        if (len + 1 <= size) {
            buf[len++] = '\n';
        }
#endif
    }
    return len;
}

void xt_trace_assert_dump_internal(ASSERT_DUMP_ARGS)
{
    const uint32_t *p_regs;
    struct XT_ASSERT_INFO_T info;
    int i;

    crash_occurs[xthal_get_prid()] = true;

    int_lock_global();

    p_regs = (const uint32_t *)crash_buf;
    for (i = 0; i < ARRAY_SIZE(info.R); i++) {
        info.R[i] = p_regs[i];
    }

    info.SP = p_regs[1];
    info.PS = p_regs[15];

    info.ID = HAL_TRACE_ASSERT_ID;
    info.CPU_ID = get_cpu_id_tag();
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FILE_FUNC)
    info.FILE = file;
#elif (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FILE)
    info.FILE = scope;
#else
    info.FILE = NULL;
#endif
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FILE_FUNC)
    info.FUNC = func;
#elif (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FUNC)
    info.FUNC = scope;
#else
    info.FUNC = NULL;
#endif
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && (defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FILE) || defined(ASSERT_SHOW_FUNC))
    info.LINE = line;
#else
    info.LINE = 0;
#endif
    info.FMT = fmt;

    info.PC  = p_regs[14];
    info.SAR = p_regs[12];

    //*(volatile uint32_t *)RAM_BASE = (uint32_t)&info;

#ifdef ASSERT_MUTE_CODEC
    bool crash_mute = true;
#ifdef CP_TRACE_ENABLE
    if (get_cpu_id()) {
        // Forbid CP to access CODEC
        crash_mute = false;
    }
#endif
    if (crash_mute) {
        hal_codec_crash_mute();
    }
#endif

#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))

    static const char POSSIBLY_UNUSED desc_file[] = "FILE    : ";
    static const char POSSIBLY_UNUSED desc_func[] = "FUNCTION: ";
    static const char POSSIBLY_UNUSED desc_line[] = "LINE    : ";
    int len;
    va_list ap;

#ifdef CP_TRACE_ENABLE
    // Release all the possible trace locks
    hal_trace_cp_force_unlock();
#endif
    // Continue the trace
    hal_trace_force_continue();

#ifdef CRASH_DUMP_ENABLE
    bool full_dump = true;

#ifdef CP_TRACE_ENABLE
    if (get_cpu_id()) {
        full_dump = false;
        if (cp_notify_cb) {
            cp_notify_cb(HAL_TRACE_STATE_CRASH_ASSERT_START);
        }
    }
#endif

    if (full_dump) {
#ifdef TRACE_TO_APP
        hal_trace_app_notify_callback(HAL_TRACE_STATE_CRASH_ASSERT_START);
#endif
    }
#endif

    hal_trace_flush_buffer();

    //hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);

    len = xt_trace_print_time(TR_LEVEL_CRITICAL, TR_MODULE_NONE, &crash_buf[0], sizeof(crash_buf));
    if (len > 0) {
        hal_trace_output_linefeed();
        hal_trace_output((unsigned char *)crash_buf, len);
    }
    len = snprintf(&crash_buf[0], sizeof(crash_buf), NEW_LINE_STR "### ASSERT @ 0x%08X ###" NEW_LINE_STR, (unsigned)info.R[0] & 0x3FFFFFFF);
    hal_trace_output((unsigned char *)crash_buf, len);

#if defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FILE) || defined(ASSERT_SHOW_FUNC)
    const char separate_line[] = "----------------------------------------" NEW_LINE_STR;
#ifdef ASSERT_SHOW_FILE
    const char *file = scope;
#elif defined(ASSERT_SHOW_FUNC)
    const char *func = scope;
#endif

#if defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FILE)
    hal_trace_output((const unsigned char *)desc_file, sizeof(desc_file) - 1);
    hal_trace_output((const unsigned char *)file, strlen(file));
    hal_trace_output_linefeed();
#endif

#if defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FUNC)
    hal_trace_output((const unsigned char *)desc_func, sizeof(desc_func) - 1);
    hal_trace_output((const unsigned char *)func, strlen(func));
    hal_trace_output_linefeed();
#endif

    hal_trace_output((const unsigned char *)desc_line, sizeof(desc_func) - 1);
    len = snprintf(crash_buf, sizeof(crash_buf), "%u", line);
    hal_trace_output((const unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();

    hal_trace_output((unsigned char *)separate_line, sizeof(separate_line) - 1);

    hal_trace_flush_buffer();
#endif

    va_start(ap, fmt);
    len = xt_trace_format_va(0, crash_buf, sizeof(crash_buf), fmt, ap);
    va_end(ap);

    hal_trace_output((unsigned char *)crash_buf, len);

    hal_trace_flush_buffer();

//#ifdef ASSERT_VERBOSE_DUMP
    hal_trace_print_common_registers(info.R);
    hal_trace_print_special_stack_registers(info.SP, info.SP);

    hal_trace_print_stack(info.R[1]);

    hal_trace_print_backtrace(info.R[1], TRACE_BACKTRACE_SEARCH_WORD, TRACE_BACKTRACE_NUM);

    hal_trace_output_linefeed();

    hal_trace_flush_buffer();
//#endif

#ifdef CRASH_DUMP_ENABLE
    if (full_dump) {
        hal_trace_crash_dump_callback();
        hal_trace_flush_buffer();
        hal_sys_timer_delay(MS_TO_TICKS(5));

#ifdef CORE_DUMP
        {
            static CrashCatcherAssertRegisters regs;

            regs.msp = info.MSP;
            regs.psp = info.PSP;
            regs.assertPSR = __get_xPSR();
            regs.R.r0 = info.R[0];
            regs.R.r1 = info.R[1];
            regs.R.r2 = info.R[2];
            regs.R.r3 = info.R[3];
            regs.R.r4 = info.R[4];
            regs.R.r5 = info.R[5];
            regs.R.r6 = info.R[6];
            regs.R.r7 = info.R[7];
            regs.R.r8 = info.R[8];
            regs.R.r9 = info.R[9];
            regs.R.r10 = info.R[10];
            regs.R.r11 = info.R[11];
            regs.R.r12 = info.R[12];
            regs.R.sp = info.R[13];
            regs.R.lr = info.R[14];
            /*
             * ASSERT's pc is not important, but who calling it is more important,
             * and just setting it to lr as normal assert dump.
             */
            regs.R.pc = info.R[14];
            regs.R.psr = regs.assertPSR;

            AssertCatcher_Entry(&regs);
        }
        hal_sys_timer_delay(MS_TO_TICKS(5));
#endif

#ifdef TRACE_TO_APP
        hal_trace_app_notify_callback(HAL_TRACE_STATE_CRASH_END);
#endif
    }

#ifdef CP_TRACE_ENABLE
    if (get_cpu_id()) {
        if (cp_notify_cb) {
            cp_notify_cb(HAL_TRACE_STATE_CRASH_END);
        }
        SAFE_PROGRAM_STOP();
    }
#endif
#endif // CRASH_DUMP_ENABLE

#endif // DEBUG || REL_TRACE_ENABLE

    hal_trace_crash_end();
}
