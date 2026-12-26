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

#include "TFTPMan.h"


TaskHandle_t NetTaskHandle;
TaskHandle_t TFTP_TaskHandle;
void NetworkTask();
void TFTP_Task();




///////////////////////////
void RunRTOS()
 {
  BaseType_t Result;
  Result = xTaskCreate(NetworkTask, "Network Task", 1024, NULL, 0, &NetTaskHandle  );
  Result = xTaskCreate(TFTP_Task  , "TFTP Task"   , 1024, NULL, 0, &TFTP_TaskHandle);
  UNUSED(Result);
  vTaskStartScheduler();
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
  vTaskDelete(NULL); /* Emergency task deletion in case of break in loop existence */
 }

char Data[100] = " Output ";
void TFTP_Task()
 {
  static int cnt = 0;
  int sock;
  struct sockaddr_in server_addr;

  for(;;)
   {
	snprintf(Data, sizeof(Data), "Data %d", cnt);
	cnt++;
    if(OpenConnection(DESTIN_IP, &sock, &server_addr) == 0)
     {
      tftp_get_file(&sock, &server_addr, "TestServer.txt", on_data_cb, NULL, 0);
      tftp_put_file(&sock, &server_addr, "OutFile.txt", (uint8_t*)Data, strlen(Data));
      CloseConnection(sock);
     }
    vTaskDelay(pdMS_TO_TICKS(1000));
   }
  vTaskDelete(NULL); /* Emergency task deletion in case of break in loop existence */
 }





