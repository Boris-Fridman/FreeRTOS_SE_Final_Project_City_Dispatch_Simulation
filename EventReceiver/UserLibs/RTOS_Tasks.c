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


#include "lwip/sockets.h"
#include "lwip/inet.h"
//#include "cmsis_os.h"
#include <string.h>
#include <stdint.h>



typedef  void (*on_data_cb_def)(uint8_t *data, uint16_t len, uint16_t block);


TaskHandle_t NetTaskHandle;
TaskHandle_t TFTP_TaskHandle;
void NetworkTask();
void TFTP_Task();



int tftp_get_file(const char *server_ip, const char *filename, on_data_cb_def on_data_cb);
int tftp_put_file(const char *server_ip, const char *filename, const uint8_t *file_data, uint32_t total_len);

void on_data_cb(uint8_t *data, uint16_t len, uint16_t block);


int OpenConnection(const char *server_ip, int *sock, struct sockaddr_in *server_addr);
int CloseConnection(int sock);


void RunRTOS()
 {
  BaseType_t Result;
  Result = xTaskCreate(NetworkTask, "Network Task", 1024, NULL, 0, &NetTaskHandle  );
  Result = xTaskCreate(TFTP_Task  , "TFTP Task"   , 1024, NULL, 0, &TFTP_TaskHandle);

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
  vTaskDelete(NULL); /* Emergency task deletion in case of break in loop existence */
 }

char Data[100] = " Output ";
void TFTP_Task()
 {
  static int cnt = 0;
  for(;;)
   {
	snprintf(Data, sizeof(Data), "Data %d", cnt);
	cnt++;
	tftp_get_file(DESTIN_IP, "TestServer.txt", on_data_cb);
	tftp_put_file(DESTIN_IP, "OutFile.txt", (char*)Data, strlen(Data));
    vTaskDelay(pdMS_TO_TICKS(1000));
   }
  vTaskDelete(NULL); /* Emergency task deletion in case of break in loop existence */
 }




#define TFTP_BLOCK_SIZE     512
#define TFTP_MAX_PKT_SIZE   (4 + TFTP_BLOCK_SIZE) // 2B Opcode + 2B Block# + 512B Data


int tftp_get_file(const char *server_ip, const char *filename, on_data_cb_def on_data_cb)
 {
  int sock;
  int result;
  struct sockaddr_in server_addr, from_addr;
  socklen_t from_len = sizeof(from_addr);
  uint8_t tx_buf[128];
  uint8_t rx_buf[TFTP_MAX_PKT_SIZE];

  // 1. Create UDP Socket
  result = OpenConnection(server_ip, &sock, &server_addr);
  if(result!=0)
   return result;
//  sock = lwip_socket(AF_INET, SOCK_DGRAM, 0);
//  if (sock < 0)
//   return -1;
//
//  // Set a 3-second receive timeout
//  struct timeval tv = { .tv_sec = 3, .tv_usec = 0 };
//  lwip_setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
//
//  memset(&server_addr, 0, sizeof(server_addr));
//  server_addr.sin_family = AF_INET;
//  server_addr.sin_port = htons(SERVER_PORT);
//  inet_aton(server_ip, &server_addr.sin_addr);

  // 2. Build Read Request (RRQ): [Opcode (2B)] [Filename] [0] ["octet"] [0]
  int idx = 0;
  tx_buf[idx++] = 0;
  tx_buf[idx++] = OP_RRQ;

  size_t fname_len = strlen(filename) + 1;
  memcpy(&tx_buf[idx], filename, fname_len);
  idx += fname_len;

  memcpy(&tx_buf[idx], "octet", 6);
  idx += 6;

  // 3. Send RRQ to Port 69
  if (lwip_sendto(sock, tx_buf, idx, 0, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
   {
    lwip_close(sock);
    return -2;
   }

  uint16_t expected_block = 1;
  int rx_len;

  // 4. Receive DATA packets and send ACKs
  while (1)
   {
    rx_len = lwip_recvfrom(sock, rx_buf, sizeof(rx_buf), 0, (struct sockaddr *)&from_addr, &from_len);
    if (rx_len < 4)
     {
      // Timeout or malformed packet
      lwip_close(sock);
      return -3;
     }

    uint16_t opcode = (rx_buf[0] << 8) | rx_buf[1];
    uint16_t block_num = (rx_buf[2] << 8) | rx_buf[3];

    if (opcode == OP_ERROR)
     {
      lwip_close(sock);
      return -4;
     }

    if (opcode == OP_DATA && block_num == expected_block)
     {
      uint16_t data_len = rx_len - 4;

      // Pass payload to your Flash/SD/RAM handler
      if (on_data_cb && data_len > 0)
       {
        on_data_cb(&rx_buf[4], data_len, block_num);
       }

      // Build and send ACK to the server's ephemeral port (from_addr)
      uint8_t ack_pkt[4] = { 0, OP_ACK, rx_buf[2], rx_buf[3] };
      lwip_sendto(sock, ack_pkt, 4, 0, (struct sockaddr *)&from_addr, from_len);

      expected_block++;

      // Last packet is strictly less than 512 bytes of data
      if (data_len < TFTP_BLOCK_SIZE)
       {
        break;
       }
     }
   }

  CloseConnection(sock);
  //lwip_close(sock);
  return 0;
 }

int tftp_put_file(const char *server_ip, const char *filename, const uint8_t *file_data, uint32_t total_len)
 {
  int sock;
  struct sockaddr_in server_addr, from_addr;
  socklen_t from_len = sizeof(from_addr);
  uint8_t tx_buf[TFTP_MAX_PKT_SIZE];
  uint8_t rx_buf[64];
  int result;

  result = OpenConnection(server_ip, &sock, &server_addr);
  if(result!=0)
   return result;


//  sock = lwip_socket(AF_INET, SOCK_DGRAM, 0);
//  if (sock < 0)
//   return -1;
//
//  struct timeval tv = { .tv_sec = 3, .tv_usec = 0 };
//  lwip_setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
//
//  memset(&server_addr, 0, sizeof(server_addr));
//  server_addr.sin_family = AF_INET;
//  server_addr.sin_port = htons(SERVER_PORT);
//  inet_aton(server_ip, &server_addr.sin_addr);

  // 1. Build Write Request (WRQ): [Opcode 2 (2B)] [Filename] [0] ["octet"] [0]
  int idx = 0;
  tx_buf[idx++] = 0;
  tx_buf[idx++] = OP_WRQ;

  size_t fname_len = strlen(filename) + 1;
  memcpy(&tx_buf[idx], filename, fname_len);
  idx += fname_len;

  memcpy(&tx_buf[idx], "octet", 6);
  idx += 6;

  // 2. Send WRQ to Port 69
  if (lwip_sendto(sock, tx_buf, idx, 0, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
   {
    lwip_close(sock);
    return -2;
   }

  // 3. Wait for initial ACK (Block 0) from server's ephemeral port
  int rx_len = lwip_recvfrom(sock, rx_buf, sizeof(rx_buf), 0, (struct sockaddr *)&from_addr, &from_len);
  if (rx_len < 4)
   {
    lwip_close(sock);
    return -3; // Timeout
   }

  uint16_t opcode = (rx_buf[0] << 8) | rx_buf[1];
  uint16_t ack_block = (rx_buf[2] << 8) | rx_buf[3];
  if (opcode != OP_ACK || ack_block != 0)
   {
    lwip_close(sock);
    return -4; // Server rejected WRQ (e.g., missing --create or permissions)
   }

  // 4. Send DATA packets (starting at Block 1) and wait for ACKs
  uint16_t block_num = 1;
  uint32_t offset = 0;

  while (1)
   {
    uint32_t remaining = total_len - offset;
    uint16_t chunk_len = (remaining >= TFTP_BLOCK_SIZE) ? TFTP_BLOCK_SIZE : (uint16_t)remaining;

    // Build DATA packet: [Opcode 3 (2B)] [Block# (2B)] [Data (0..512B)]
    tx_buf[0] = 0;
    tx_buf[1] = OP_DATA;
    tx_buf[2] = (block_num >> 8) & 0xFF;
    tx_buf[3] = block_num & 0xFF;

    if (chunk_len > 0)
     {
      memcpy(&tx_buf[4], &file_data[offset], chunk_len);
     }

    // Send to the ephemeral port captured in from_addr
    if (lwip_sendto(sock, tx_buf, 4 + chunk_len, 0, (struct sockaddr *)&from_addr, from_len) < 0)
     {
      lwip_close(sock);
      return -5;
     }

    // Wait for ACK matching block_num
    rx_len = lwip_recvfrom(sock, rx_buf, sizeof(rx_buf), 0, (struct sockaddr *)&from_addr, &from_len);
    if (rx_len < 4)
     {
      lwip_close(sock);
      return -6;
     }

    opcode = (rx_buf[0] << 8) | rx_buf[1];
    ack_block = (rx_buf[2] << 8) | rx_buf[3];

    if (opcode == OP_ERROR || opcode != OP_ACK || ack_block != block_num)
     {
      lwip_close(sock);
      return -7;
     }

    offset += chunk_len;
    block_num++;

    // Transfer ends when a packet with < 512 bytes of data is ACKed
    // Note: If total_len is an exact multiple of 512, the loop runs one more time to send a 0-byte DATA packet
    if (chunk_len < TFTP_BLOCK_SIZE)
     {
      break;
     }
   }

  CloseConnection(sock);
  //lwip_close(sock);
  return 0;
 }



void on_data_cb(uint8_t *data, uint16_t len, uint16_t block)
 {
  char strtoprint[TFTP_BLOCK_SIZE + 2];
  strncpy(strtoprint, (char*)data, MIN(TFTP_BLOCK_SIZE, len));
  printf("%s\n\r", strtoprint);
 }


int OpenConnection(const char *server_ip, int *sock, struct sockaddr_in *server_addr)
 {
  // 1. Create UDP Socket
  *sock = lwip_socket(AF_INET, SOCK_DGRAM, 0);
  if (*sock < 0)
   return -1;

  // Set a 3-second receive timeout
  struct timeval tv = { .tv_sec = 3, .tv_usec = 0 };
  lwip_setsockopt(*sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

  memset(server_addr, 0, sizeof(*server_addr));
  server_addr->sin_family = AF_INET;
  server_addr->sin_port = htons(SERVER_PORT);
  inet_aton(server_ip, &server_addr->sin_addr);

  return 0;
 }

int CloseConnection(int sock)
 {
  lwip_close(sock);
  return 0;
 }

