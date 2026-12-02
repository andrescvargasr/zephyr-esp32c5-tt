/**
 * @file _start_threads.c
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.1
 * @date 2024-07-24
 *
 * Define and initialize the Threads and Workqueues for the project.
 */

// Parameters
#include "params.h"

// Threads
#ifdef THD_0
#include "thd_0.h"
#endif // THD_0
#ifdef THD_1
#include "thd_1.h"
#endif // THD_1
#ifdef THD_TIM1
#include "thd_tim1.h"
#endif
#ifdef THD_WQ
#include "thd_wq.h"
#endif
#ifdef THD_NVS
#include "thd_nvs.h"
#endif
#ifdef THD_STIMULATION
#include "thd_stimulation.h"
#endif
#ifdef THD_STIMULATION_TIME
#include "thd_stimulation_time.h"
#endif

#define THD_STACKSIZE 512 // Should always be a power of two.
#define THREAD0_PRIORITY K_PRIO_PREEMPT(2)
#define THREAD1_PRIORITY K_PRIO_PREEMPT(3)
#define THREAD_NVS_PRIORITY K_PRIO_PREEMPT(5) // Each thread the read NVS must
											  // be a low priority in order to activate it!
#define THREAD_STIMULATION_PRIORITY K_PRIO_PREEMPT(5)
#define THREAD_DAC_PRIORITY K_PRIO_PREEMPT(5)
#define THREAD_SWITCH_PRIORITY K_PRIO_PREEMPT(5)
#define THREAD_TIM1_PRIORITY K_PRIO_PREEMPT(5)
#define THREAD_STIMULATION_TIME_PRIORITY K_PRIO_PREEMPT(5)

// Workqueue thread
#ifndef WORQ_THREAD_STACK_SIZE
#define WORQ_THREAD_STACK_SIZE 512
#endif
#ifndef WORKQ_PRIORITY
#define WORKQ_PRIORITY K_PRIO_PREEMPT(CONFIG_NUM_PREEMPT_PRIORITIES)
#endif

#define DELAY_THD 10 // Wait for uart setting

/******************************************************************************/
/*                          Zephyr Workqueue Table	                          */
/******************************************************************************/
// #ifdef THD_WQ
// K_THREAD_STACK_DEFINE(my_stack_area, WORQ_THREAD_STACK_SIZE * 2); // Check first thd_wq.c
// #endif

/******************************************************************************/
/*                          Zephyr Message Queue	                          */
/******************************************************************************/
// K_FIFO_DEFINE(my_fifo);

/******************************************************************************/
/*                          Zephyr Multithreading Table                       */
/******************************************************************************/
#ifdef THD_0
K_THREAD_DEFINE(thd0, THD_STACKSIZE, thread0, NULL, NULL, NULL,
				THREAD0_PRIORITY, 0, 0);
#endif // End THD_0
#ifdef THD_1
K_THREAD_DEFINE(thd1, THD_STACKSIZE, thread1, NULL, NULL, NULL,
				THREAD1_PRIORITY, 0, 0);
#endif // End THD_1
// NVS must be define before threads that need to read parameters!
#ifdef THD_NVS
K_THREAD_DEFINE(thd_nvs, (3 * THD_STACKSIZE), thread_nvs, NULL, NULL, NULL,
				THREAD_NVS_PRIORITY, 0, (300 * DELAY_THD));
#endif // End THD_NVS
#ifdef THD_TIM1
K_THREAD_DEFINE(thd_tim1, THD_STACKSIZE * 2, thread_tim1, NULL, NULL, NULL,
				THREAD_TIM1_PRIORITY, 0, DELAY_THD);
#endif // End THD_TIM1
#ifdef THD_STIMULATION
K_THREAD_DEFINE(thd_stimulation, (THD_STACKSIZE * 3), thread_stimulation, NULL, NULL, NULL, THREAD_STIMULATION_PRIORITY, 0, (350 * DELAY_THD)); // Waiting NVS
#endif
// End THD_STIMULATION

#ifdef THD_STIMULATION_TIME
K_THREAD_DEFINE(thd_stimulation_time, (THD_STACKSIZE * 2), thread_stimulation_time, NULL, NULL, NULL, THREAD_STIMULATION_TIME_PRIORITY, 0, (200 * DELAY_THD)); // Delay to wait NVS
#endif																															 // End THD_STIMULATION_TIME
