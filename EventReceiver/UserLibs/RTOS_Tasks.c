#include "RTOS_Tasks.h"

#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"

TaskHandle_t NetTaskHandle;
void NetworkTask();


void RunRTOS()
 {
  BaseType_t Result;
  Result = xTaskCreate(NetworkTask, "Network Task", 1024, NULL, 0, &NetTaskHandle);

  vTaskStartScheduler();
 }



void NetworkTask()
 {
  /* init code for LWIP */
  MX_LWIP_Init();
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
    vTaskDelay(1);
  }
  /* USER CODE END StartDefaultTask */

 }
