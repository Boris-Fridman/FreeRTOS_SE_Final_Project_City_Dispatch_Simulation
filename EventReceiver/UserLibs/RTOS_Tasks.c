#include "RTOS_Tasks.h"

#include <stdio.h>
#include <stdlib.h>

#include "CommonData.h"
#include "dhcp.h"
#include "lwip.h"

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


/*----------------------------------------------------------------------------------------------------------------------*/
/*  Waits until the network connection is established.                                                                  */
void Wait_for_DHCP(void)   // In the future will be moved to another more sutable library.
 {
  extern struct netif gnetif;
  while (gnetif.ip_addr.addr == 0)
   {
    vTaskDelay(pdMS_TO_TICKS(100)); /* Wait until DHCP assigns an IP */
   }
  while (!dhcp_supplied_address(&gnetif))
   {
	vTaskDelay(pdMS_TO_TICKS(100));    /* Now safe to start UDP communication */
   }

  /* Proceed with Netconn UDP client... */
 }



void NetworkTask()
 {
  extern struct netif gnetif;
  netif_set_hostname(&gnetif, HOST_NAME);
  /* init code for LWIP */
  MX_LWIP_Init();
  Wait_for_DHCP();
  netif_set_hostname(&gnetif, HOST_NAME);

  /* Infinite loop */
  for(;;)
  {
    vTaskDelay(1);
  }

 }
