#include <stdint.h>
#include <hc32f4a0.h>
#include <hc32_ll.h>
#include <hc32_ll_swdt.h>
#include <time.h>
#include <xizi.h>
#include <user_api.h>
#include "lte/lte.h"

// ARM Cortex-M4 System Control Block (SCB) registers
#define SCB_AIRCR_OFFSET        0x0CUL
#define SCB_AIRCR               (*(volatile uint32_t*)(SCB_BASE + SCB_AIRCR_OFFSET))

// AIRCR register bit definitions
#define SCB_AIRCR_VECTKEY_Pos   16U
#define SCB_AIRCR_VECTKEY_Msk   (0xFFFFUL << SCB_AIRCR_VECTKEY_Pos)
#define SCB_AIRCR_VECTKEY       (0x05FAUL << SCB_AIRCR_VECTKEY_Pos)
#define SCB_AIRCR_SYSRESETREQ_Pos 2U
#define SCB_AIRCR_SYSRESETREQ_Msk (1UL << SCB_AIRCR_SYSRESETREQ_Pos)

/**
 * @brief Perform ARM Cortex-M4 software reset
 * @note This function will not return as it triggers a system reset
 */
void system_reset(void) {
    // Disable interrupts to prevent any interference during reset
    __asm volatile ("cpsid i" : : : "memory");
    
    // Ensure all pending memory operations are completed
    __asm volatile ("dsb" : : : "memory");
    
    // Set the SYSRESETREQ bit in AIRCR register
    // The VECTKEY field must be written with 0x05FA for the write to be accepted
    SCB_AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ_Msk;
    
    // Ensure the reset request is processed
    __asm volatile ("dsb" : : : "memory");
    
    // Wait for reset to occur
    while (1) {
        __asm volatile ("nop");
    }
}


void watchdog_feed() {
    SWDT_FeedDog();
}

void watchdog_start() {
    stc_swdt_init_t stcSwdtInit;

    stcSwdtInit.u32ClockDiv = SWDT_CLK_DIV32;
    stcSwdtInit.u32CountPeriod = SWDT_CNT_PERIOD4096;
    stcSwdtInit.u32RefreshRange = SWDT_RANGE_0TO100PCT;
    stcSwdtInit.u32LPMCount = SWDT_LPM_CNT_CONTINUE;
    stcSwdtInit.u32ExceptionType = SWDT_EXP_TYPE_RST;

    // Initialize the watchdog timer
    (void)SWDT_Init(&stcSwdtInit);

    SWDT_FeedDog();
}

static time_t _epoch;
static uint32_t last_time;

time_t time(time_t *t) {
    uint32_t cur_sys_time = CalculateTimeMsFromTick(CurrentTicksGain()) / 1000;
    uint32_t duration = cur_sys_time - last_time;
    time_t now = _epoch + duration;
    if(t) {
        *t = now;
    }
    return now;
}

int system_time_init() {
    if(lte_time_sync(&_epoch) < 0) {
        return -1;
    }
    last_time = CalculateTimeMsFromTick(CurrentTicksGain()) / 1000;
    return 0;
}

extern DoubleLinklistType xiaoshan_task_head;

#ifdef KERNEL_SEMAPHORE
extern DoubleLinklistType k_sem_list;
#endif

#ifdef KERNEL_MUTEX
extern DoubleLinklistType k_mutex_list;
#endif

#ifdef KERNEL_EVENT
extern DoubleLinklistType k_event_list;
#endif

#ifdef KERNEL_MESSAGEQUEUE
extern DoubleLinklistType k_mq_list;
#endif

#ifdef KERNEL_SOFTTIMER
extern DoubleLinklistType k_timer_list;
#endif

#ifdef KERNEL_MEMBLOCK
extern DoubleLinklistType xiaoshan_memgather_head;
#endif

extern DoubleLinklistType bus_linklist;

// long ShowTask(void)
// {
//     int k = 0;
//     x_ubase lock = 0;
//     uint8 stat = 0;
//     uint8 *ptr = NONE;
//     const char *item_title = "TASK";
//     struct TaskDescriptor *task = NONE;
//     DoubleLinklistType *nodelink = NONE;

//     KPrintf("*************************************************************************************************\n");
// #ifdef ARCH_SMP
//     for(k = 0;k < CPU_NUMBERS; k++){
//         KPrintf(" CPU[%d] CURRENT RUNNING TASK[ %s ] PRI[ %d ] \n",k,Assign.smp_os_running_task[k]->task_base_info.name,Assign.smp_os_running_task[k]->task_dync_sched_member.cur_prio);
//     }
// #else
//     KPrintf(" CURRENT RUNNING TASK[ %s ] PRI[ %d ]\n",Assign.os_running_task->task_base_info.name,Assign.os_running_task->task_dync_sched_member.cur_prio);
// #endif

// #ifdef SCHED_POLICY_RR_REMAINSLICE
//     KPrintf(" SCHED POLICY [ RR_REMAINSLICE ]\n");
// #endif
// #ifdef SCHED_POLICY_RR
//     KPrintf(" SCHED POLICY [ RR ]\n");
// #endif
// #ifdef SCHED_POLICY_FIFO
//     KPrintf(" SCHED POLICY [ FIFO ]\n");
// #endif

//     KPrintf("*************************************************************************************************\n");
// #ifndef SCHED_POLICY_FIFO
// #ifdef ARCH_SMP
//     KPrintf(" STAT    ID  %-*.s   PRI CORE STACK_DEPTH USED  LEFT_TICKS  ERROR_STAT\n", NAME_NUM_MAX, item_title); 
// #else
//     KPrintf(" STAT    ID  %-*.s  PRI STACK_DEPTH  USED  LEFT_TICKS  ERROR_STAT\n", NAME_NUM_MAX, item_title);
// #endif
// #else
// #ifdef ARCH_SMP
//     KPrintf(" STAT    ID  %-*.s   PRI CORE STACK_DEPTH USED  ERROR_STAT\n", NAME_NUM_MAX, item_title); 
// #else
//     KPrintf(" STAT    ID  %-*.s  PRI STACK_DEPTH  USED  ERROR_STAT\n", NAME_NUM_MAX, item_title);
// #endif
// #endif
    
//     lock = CriticalAreaLock();
//     DOUBLE_LINKLIST_FOR_EACH(nodelink, &xiaoshan_task_head) {
//         task = CONTAINER_OF(nodelink, struct TaskDescriptor, link);
//         if(NONE != task) {
//             stat = KTaskStatGet(task);
//             if (stat == KTASK_READY)        KPrintf(" READY  ");
//             else if (stat == KTASK_SUSPEND) KPrintf(" SUSPEND");
//             else if (stat == KTASK_INIT)    KPrintf(" INIT   ");
//             else if (stat == KTASK_CLOSE)   KPrintf(" CLOSE  ");
//             else if (stat == KTASK_RUNNING) KPrintf(" RUNNING");

// #ifdef ARCH_SMP
//             KPrintf("%3d  %-*.*s  %3d %3d ", task->id.id,NAME_NUM_MAX, NAME_NUM_MAX, task->task_base_info.name, task->task_dync_sched_member.cur_prio,task->task_smp_info.runing_coreid );

// #else
//             KPrintf("%3d  %-*.*s %3d ", task->id.id,NAME_NUM_MAX, NAME_NUM_MAX, task->task_base_info.name, task->task_dync_sched_member.cur_prio);
// #endif
                    
// #ifndef SCHED_POLICY_FIFO
//             ptr = (uint8 *)task->task_base_info.stack_start;
//             while (*ptr == '#')ptr ++;

//             KPrintf("     %-10d%d%%     %-10d%04d\n",
//                     task->task_base_info.stack_depth,
//                     (task->task_base_info.stack_depth - ((x_ubase) ptr - (x_ubase) task->task_base_info.stack_start)) * 100 / task->task_base_info.stack_depth,
//                     task->task_dync_sched_member.rest_timeslice, task->exstatus);

// #else
//             ptr = (uint8 *)task->task_base_info.stack_start;
//             while (*ptr == '#')ptr ++;

//             KPrintf("     %-10d%d%%     %04d\n",
//                     task->task_base_info.stack_depth,
//                     (task->task_base_info.stack_depth - ((x_ubase) ptr - (x_ubase) task->task_base_info.stack_start)) * 100 / task->task_base_info.stack_depth, task->exstatus);

// #endif
//         }

//     }
//     CriticalAreaUnLock(lock);    

//     KPrintf("*************************************************************************************************\n");

//     return 0;
// }