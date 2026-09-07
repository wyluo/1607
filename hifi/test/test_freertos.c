/*
 * FreeRTOS V202107.00
 * Copyright (C) 2020 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * http://www.FreeRTOS.org
 * http://aws.amazon.com/freertos
 *
 * 1 tab == 4 spaces!
 */

/******************************************************************************
 * This project provides two demo applications:
 * - A simple blinky style demo application.
 * - A more comprehensive test and demo application.
 * The mainCREATE_SIMPLE_BLINKY_DEMO_ONLY macro is used to select between the two.
 *
 * The simply blinky demo is implemented and described in the file main_blinky.c.
 * The more comprehensive test and demo application is implemented and described
 * in the file main_full.c.
 *
 * This file implements the code that is not demo specific, including the FreeRTOS
 * hook functions.
 *
 *******************************************************************************
 */

/* Standard includes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "semphr.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "cmsis_os.h"
/**
 * Priorities at which the tasks are created.
 */
#define mainQUEUE_RECEIVE_TASK_PRIORITY		( osPriorityNormal + 2 )
#define	mainQUEUE_SEND_TASK_PRIORITY		( osPriorityNormal + 1 )

/**
 * The rate at which data is sent to the queue.  The times are converted from
 * milliseconds to ticks using the pdMS_TO_TICKS() macro.
 */
#define mainTASK_SEND_FREQUENCY_MS			pdMS_TO_TICKS( 2000UL )
#define mainTIMER_SEND_FREQUENCY_MS			pdMS_TO_TICKS( 8000UL )

/**
 * The number of items the queue can hold at once.
 */
#define mainQUEUE_LENGTH					( 2 )

/**
 * The values sent to the queue receive task from the queue send task and the
 * queue send software timer respectively.
 */
#define mainVALUE_SENT_FROM_TASK			( 1000UL )
#define mainVALUE_SENT_FROM_TIMER			( 2000UL )
/*-----------------------------------------------------------*/

void vAssertCalled( unsigned long ulLine, const char * const pcFileName );
/**
 * The tasks as described in the comments at the top of this file.
 */
void task_get_run_time_stats(void const *pvParameters);
static void prvQueueReceiveTask( void const *pvParameters );
static void prvQueueSendTask( void const *pvParameters );

/**
 * The callback function executed when the software timer expires.
 */
static void prvQueueSendTimerCallback( void const * xTimerHandle );
/*-----------------------------------------------------------*/

/**
 * The queue used by both tasks.
 */
static osMessageQId xQueue = NULL;

/**
 * A software timer that is started from the tick hook.
 */
static osTimerId xTimer = NULL;

/**
 * Prototypes for the standard FreeRTOS application hook (callback) functions
 * implemented within this file.
 *
 * @see http://www.freertos.org/a00016.html
 */
void vApplicationMallocFailedHook( void );
void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName );
void vApplicationTickHook( void );

osThreadDef(prvQueueReceiveTask, mainQUEUE_RECEIVE_TASK_PRIORITY, 1,
										(configMINIMAL_STACK_SIZE * 4), "RX");

osThreadDef(prvQueueSendTask, mainQUEUE_SEND_TASK_PRIORITY, 1,
										(configMINIMAL_STACK_SIZE), "TX");

osThreadDef(task_get_run_time_stats, mainQUEUE_SEND_TASK_PRIORITY, 1,
    (configMINIMAL_STACK_SIZE * 4), "RunStats");

osTimerDef(Timer_def, prvQueueSendTimerCallback);

osMessageQDef(xQueue_def, mainQUEUE_LENGTH, sizeof( uint32_t ));

//osThreadCreate(&prvQueueReceiveTask_m, NULL);
#define DEFINE(sym,val) \
    printf("#define %s %d /* %s */\n", #sym, (val), #val)
/*-----------------------------------------------------------*/

void frxt_blinky( void )
{
	osStatus_t  status;// function return status
	const TickType_t xTimerPeriod = mainTIMER_SEND_FREQUENCY_MS;

	/* Create the queue. */

	xQueue = osMessageCreate(osMessageQ(xQueue_def), xQueue);
	TRACE_IMM(0, "%s line %d \r\n", __func__, __LINE__ );

	if( xQueue != NULL ){
		/* Start the two tasks as described in the comments at the top of this*/
		osThreadCreate(osThread(prvQueueReceiveTask), NULL);

		osThreadCreate(osThread(prvQueueSendTask), NULL);
		/* Create the software timer, but don't start it yet. */
		if (xTimer == NULL) {
			xTimer = osTimerCreate(osTimer(Timer_def), osTimerPeriodic, NULL);
		}
		if (xTimer != NULL) {
			status = osTimerStart(xTimer, xTimerPeriod);
			if(status == osOK){
				TRACE_IMM(0, "osTimerStart success! \r\n" );
			}else{
				TRACE_IMM(0, "osTimerStart fail %d!\r\n",  status);
			}
		}
		/* Start the tasks and timer running. */
	}

	/* If all is well, the scheduler will now be running, and the following
	 * line will never be reached.  If the following line does execute, then
	 * there was insufficient FreeRTOS heap memory available for the idle and/or
	 * timer tasks	to be created.  See the memory management section on the
	 * FreeRTOS web site for more details. */

	TRACE(0, "hifi4 freertos run!\r\n");
}
/*-----------------------------------------------------------*/

static void prvQueueSendTask( void const *pvParameters )
{
	TickType_t xNextWakeTime;
	const TickType_t xBlockTime = mainTASK_SEND_FREQUENCY_MS;
	const uint32_t ulValueToSend = mainVALUE_SENT_FROM_TASK;

	/* Prevent the compiler warning about the unused parameter. */
	( void ) pvParameters;

	/* Initialise xNextWakeTime - this only needs to be done once. */
	//xNextWakeTime = xTaskGetTickCount();
	xNextWakeTime = osKernelGetTickCount();
	for( ;; ){
		/* Place this task in the blocked state until it is time to run again.
		 * The block time is specified in ticks, pdMS_TO_TICKS() was used to
		 * convert a time specified in milliseconds into a time specified in ticks.
		 * While in the Blocked state this task will not consume any CPU time. */
		xNextWakeTime += xBlockTime;
		osDelayUntil(xNextWakeTime);

		/* Send to the queue - causing the queue receive task to unblock and
		 * write to the console.  0 is used as the block time so the send operation
		 * will not block - it shouldn't need to block as the queue should always
		 * have at least one space at this point in the code. */
		osMessageQueuePut( xQueue, &ulValueToSend, 0, 0U );
	}
}
/*-----------------------------------------------------------*/

static void prvQueueSendTimerCallback( void const *xTimerHandle )
{
	const uint32_t ulValueToSend = mainVALUE_SENT_FROM_TIMER;

	/* This is the software timer callback function.  The software timer has a
	 * period of two seconds and is reset each time a key is pressed.  This
	 * callback function will execute if the timer expires, which will only happen
	 * if a key is not pressed for two seconds. */

	/* Avoid compiler warnings resulting from the unused parameter. */
	( void ) xTimerHandle;

	/* Send to the queue - causing the queue receive task to unblock and
	 * write out a message.  This function is called from the timer/daemon task,
	 * so must not block.  Hence the block time is set to 0. */
	osMessageQueuePut( xQueue, &ulValueToSend, 0, 0U );

	TRACE(0, "prvQueueSendTimerCallback message\r\n" );
}
/*-----------------------------------------------------------*/

static void prvQueueReceiveTask( void const *pvParameters )
{
	uint32_t ulReceivedValue;

	/* Prevent the compiler warning about the unused parameter. */
	( void ) pvParameters;

	for( ;; ){
		/* Wait until something arrives in the queue - this task will block
		 * indefinitely provided INCLUDE_vTaskSuspend is set to 1 in
		 * FreeRTOSConfig.h.  It will not use any CPU time while it is in the
		 * Blocked state. */
		osMessageQueueGet( xQueue, &ulReceivedValue, 0, portMAX_DELAY );

		/* To get here something must have been received from the queue, but
		 * is it an expected value? This is the only task that uses stdout so its
		 * ok to call printf() directly. Do not call printf from any other task. */
		if( ulReceivedValue == mainVALUE_SENT_FROM_TASK ){
			TRACE(0, "Message received from task\r\n" );
		}
		else if( ulReceivedValue == mainVALUE_SENT_FROM_TIMER ){
			TRACE(0, "Message received from software timer\r\n" );
		}
		else{
			TRACE(0, "Unexpected message\r\n" );
		}

	}
}

/*-----------------------------------------------------------*/
#if 1
void task_get_run_time_stats(void const *pvParameters)
{
	uint8_t task_info[512];

	/* Prevent the compiler warning about the unused parameter. */
	( void ) pvParameters;

	for ( ;; ) {

		memset(task_info, 0, sizeof(task_info));
		vTaskGetRunTimeStats((char *)task_info);
		//TRACE(0, " ****************************************************************" );
		TRACE(0, " name                        tickcount\t\t\tper" );
		DUMP8("%c", task_info, sizeof(task_info));
		TRACE(0, " *****************************************************************" );
		TRACE_FLUSH();
		memset(task_info, 0, sizeof(task_info));
		vTaskList((char *)task_info);
		TRACE(0, " name                       status\tpriv\tstack\tnumber");
		DUMP8("%c", task_info, sizeof(task_info));
		TRACE(0, " *****************************************************************" );
		TRACE_FLUSH();
		osDelay(800);
	}
}
#endif
/*-----------------------------------------------------------*/

int main_freertos( void )
{
	// osThreadCreate(osThread(task_get_run_time_stats), NULL);

	frxt_blinky();

	return 0;
}
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook( void )
{
	/* vApplicationMallocFailedHook() will only be called if
	 * configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
	 * function that will get called if a call to pvPortMalloc() fails.
	 * pvPortMalloc() is called internally by the kernel whenever a task, queue,
	 * timer or semaphore is created.  It is also called by various parts of the
	 * demo application.  If heap_1.c, heap_2.c or heap_4.c is being used, then
	 * the size of the	heap available to pvPortMalloc() is defined by
	 * configTOTAL_HEAP_SIZE in FreeRTOSConfig.h, and the xPortGetFreeHeapSize()
	 * API function can be used to query the size of free heap space that remains
	 * (although it does not provide information on how the remaining heap might be
	 * fragmented). See http://www.freertos.org/a00111.html for more information.
	 */
	vAssertCalled( __LINE__, __FILE__ );
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
	( void ) pcTaskName;
	( void ) pxTask;
	TRACE_IMM(0, "task %p name %s", pxTask, pcTaskName);
	TRACE_IMM(0, "%d-%s minisize %d", __LINE__, __func__, configMINIMAL_STACK_SIZE);
	/* Run time stack overflow checking is performed if
	 * configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  This hook
	 * function is called if a stack overflow is detected. */
	vAssertCalled( __LINE__, __FILE__ );
}
/*-----------------------------------------------------------*/

void vApplicationTickHook( void )
{
	//TRACE_IMM(0, "%d ---- %s", __LINE__, __func__);
}
/*-----------------------------------------------------------*/

void vAssertCalled( unsigned long ulLine, const char * const pcFileName )
{
//static BaseType_t xPrinted = pdFALSE;
volatile uint32_t ulSetToNonZeroInDebuggerToContinue = 0;

	/* Called if an assertion passed to configASSERT() fails.  See
	 * http://www.freertos.org/a00110.html#configASSERT for more information. */

	/* Parameters are not used. */
	( void ) ulLine;
	( void ) pcFileName;

	taskENTER_CRITICAL();
	{
		TRACE_IMM(0, "assert %ld, %s", ulLine, pcFileName);
		/* You can step out of this function to debug the assertion by using
		 * the debugger to set ulSetToNonZeroInDebuggerToContinue to a non-zero
		 * value. */
		while( ulSetToNonZeroInDebuggerToContinue == 0 ){
			__asm volatile( "NOP" );
			__asm volatile( "NOP" );
		}
	}
	taskEXIT_CRITICAL();
}
/*-----------------------------------------------------------*/
