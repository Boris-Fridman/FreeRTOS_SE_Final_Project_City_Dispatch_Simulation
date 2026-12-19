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



int tftp_get_file(int *sock, struct sockaddr_in *server_addr, const char *filename, on_data_cb_def on_data_cb);
int tftp_put_file(int *sock, struct sockaddr_in *server_addr, const char *filename, const uint8_t *file_data, uint32_t total_len);

void on_data_cb(uint8_t *data, uint16_t len, uint16_t block);


int OpenConnection(const char *server_ip, int *sock, struct sockaddr_in *server_addr);
int CloseConnection(int sock);

int LoadAccessRequest(const int *sock, const struct sockaddr_in *server_addr, const char *filename, uint8_t OpCode, uint8_t tx_buf[]);
int GetResponse(const int *sock, const struct sockaddr_in *from_addr, socklen_t *from_len, uint16_t *OpCode, uint8_t rx_buf[], size_t rx_size, uint16_t *BlockNum);

void SendAcknowledge(const int *sock, const struct sockaddr_in *from_addr, socklen_t from_len, uint8_t rx_buf[]);
int SendPacket(const int *sock, const struct sockaddr_in *from_addr, socklen_t from_len, uint8_t tx_buf[], uint16_t block_num, const uint8_t chunk[], uint16_t chunk_len);
int CheckAcknowledge(const int *sock, const struct sockaddr_in *from_addr, socklen_t *from_len, uint16_t *OpCode, uint16_t *AckBlock, uint8_t rx_buf[], size_t rx_size);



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
  int sock;
  struct sockaddr_in server_addr;

  for(;;)
   {
	snprintf(Data, sizeof(Data), "Data %d", cnt);
	cnt++;
    if(OpenConnection(DESTIN_IP, &sock, &server_addr) == 0)
     {
      tftp_get_file(&sock, &server_addr, "TestServer.txt", on_data_cb);
      tftp_put_file(&sock, &server_addr, "OutFile.txt", (uint8_t*)Data, strlen(Data));
      CloseConnection(sock);
     }
    vTaskDelay(pdMS_TO_TICKS(1000));
   }
  vTaskDelete(NULL); /* Emergency task deletion in case of break in loop existence */
 }




#define TFTP_BLOCK_SIZE     512
#define TFTP_MAX_PKT_SIZE   (4 + TFTP_BLOCK_SIZE) // 2B Opcode + 2B Block# + 512B Data


int tftp_get_file(int *sock, struct sockaddr_in *server_addr, const char *filename, on_data_cb_def on_data_cb)
 {
  struct sockaddr_in from_addr;
  socklen_t from_len = sizeof(from_addr);
  uint8_t tx_buf[128];
  uint8_t rx_buf[TFTP_MAX_PKT_SIZE];

  uint16_t expected_block = 1;
  int rx_len;

  uint16_t opcode;
  uint16_t block_num;

  if(LoadAccessRequest(sock, server_addr, filename, OP_RRQ, tx_buf) < 0)
   return -2;

  // 4. Receive DATA packets and send ACKs
  while (1)
   {
    rx_len = GetResponse(sock, &from_addr, &from_len, &opcode, rx_buf, sizeof(rx_buf), &block_num);
    if (rx_len < 4)
     {
      // Timeout or malformed packet
      return -3;
     }

    if (opcode == OP_ERROR)
     {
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
      SendAcknowledge(sock, &from_addr, from_len, rx_buf);

      expected_block++;

      // Last packet is strictly less than 512 bytes of data
      if (data_len < TFTP_BLOCK_SIZE)
       {
        break;
       }
     }
   }

  return 0;
 }

int tftp_put_file(int *sock, struct sockaddr_in *server_addr, const char *filename, const uint8_t *file_data, uint32_t total_len)
 {
  struct sockaddr_in from_addr;
  socklen_t from_len = sizeof(from_addr);
  uint8_t tx_buf[TFTP_MAX_PKT_SIZE];
  uint8_t rx_buf[64];

  int rx_len;

  uint16_t opcode;
  uint16_t ack_block;


  if(LoadAccessRequest(sock, server_addr, filename, OP_WRQ, tx_buf) < 0)
   return -2;

  // 3. Wait for initial ACK (Block 0) from server's ephemeral port
  rx_len = GetResponse(sock, &from_addr, &from_len, &opcode, rx_buf, sizeof(rx_buf), &ack_block);
  if (rx_len < 4)
   {
    return -3; // Timeout
   }

  if (opcode != OP_ACK || ack_block != 0)
   {
    return -4; // Server rejected WRQ (e.g., missing --create or permissions)
   }

  // 4. Send DATA packets (starting at Block 1) and wait for ACKs
  uint16_t block_num = 1;
  uint32_t offset = 0;

  while (1)
   {
    uint32_t remaining = total_len - offset;
    uint16_t chunk_len = (remaining >= TFTP_BLOCK_SIZE) ? TFTP_BLOCK_SIZE : (uint16_t)remaining;


    if(SendPacket(sock, &from_addr, from_len, tx_buf, block_num, &file_data[offset], chunk_len) < 0)
     {
      return -5;
     }

    // Wait for ACK matching block_num
    rx_len = CheckAcknowledge(sock, &from_addr, &from_len, &opcode, &ack_block, rx_buf, sizeof(rx_buf));
    if (rx_len < 4)
     {
      return -6;
     }

    if (opcode == OP_ERROR || opcode != OP_ACK || ack_block != block_num)
     {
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

  return 0;
 }



void on_data_cb(uint8_t *data, uint16_t len, uint16_t block)
 {
  char strtoprint[TFTP_BLOCK_SIZE + 2] = {0};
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

int LoadAccessRequest(const int *sock, const struct sockaddr_in *server_addr, const char *filename, uint8_t OpCode, uint8_t tx_buf[])
 {
  // 2. Build Read Request (RRQ): [Opcode (2B)] [Filename] [0] ["octet"] [0]
  int idx = 0;
  tx_buf[idx++] = 0;
  tx_buf[idx++] = OpCode;

  size_t fname_len = strlen(filename) + 1;
  memcpy(&tx_buf[idx], filename, fname_len);
  idx += fname_len;

  memcpy(&tx_buf[idx], "octet", 6);
  idx += 6;

  // 3. Send RRQ to Port 69
  if (lwip_sendto(*sock, tx_buf, idx, 0, (struct sockaddr *)server_addr, sizeof(*server_addr)) < 0)
   {
    return -2;
   }
 return 0;
 }


int GetResponse(const int *sock, const struct sockaddr_in *from_addr, socklen_t *from_len, uint16_t *OpCode, uint8_t rx_buf[], size_t rx_size, uint16_t *BlockNum)
 {
  int rx_len;
  rx_len = lwip_recvfrom(*sock, rx_buf, rx_size, 0, (struct sockaddr *)from_addr, from_len);
  if (rx_len >= 4)
   {
    if(OpCode != NULL)*OpCode = (((uint16_t)rx_buf[0] << 8) | ((uint16_t)rx_buf[1]));
    if(BlockNum != NULL)*BlockNum = (((uint16_t)rx_buf[2] << 8) | ((uint16_t)rx_buf[3]));
   }
  return rx_len;
 }

void SendAcknowledge(const int *sock, const struct sockaddr_in *from_addr, socklen_t from_len, uint8_t rx_buf[])
 {
  // Build and send ACK to the server's ephemeral port (from_addr)
  uint8_t ack_pkt[4] = { 0, OP_ACK, rx_buf[2], rx_buf[3] };
  lwip_sendto(*sock, ack_pkt, 4, 0, (struct sockaddr *)from_addr, from_len);
 }

int SendPacket(const int *sock, const struct sockaddr_in *from_addr, socklen_t from_len, uint8_t tx_buf[], uint16_t block_num, const uint8_t chunk[], uint16_t chunk_len)
 {
  // Build DATA packet: [Opcode 3 (2B)] [Block# (2B)] [Data (0..512B)]
  tx_buf[0] = 0;
  tx_buf[1] = OP_DATA;
  tx_buf[2] = (block_num >> 8) & 0xFF;
  tx_buf[3] = block_num & 0xFF;

  if (chunk_len > 0)
   {
    memcpy(&tx_buf[4], chunk, chunk_len);
   }

  // Send to the ephemeral port captured in from_addr
  return lwip_sendto(*sock, tx_buf, 4 + chunk_len, 0, (struct sockaddr *)from_addr, from_len);
 }

int CheckAcknowledge(const int *sock, const struct sockaddr_in *from_addr, socklen_t *from_len, uint16_t *OpCode, uint16_t *AckBlock, uint8_t rx_buf[], size_t rx_size)
 {
  int rx_len;
  // Wait for ACK matching block_num
  rx_len = lwip_recvfrom(*sock, rx_buf, rx_size, 0, (struct sockaddr *)from_addr, from_len);
  if (rx_len >= 4)
   {
    *OpCode = (rx_buf[0] << 8) | rx_buf[1];
    *AckBlock = (rx_buf[2] << 8) | rx_buf[3];
   }
  return rx_len;
 }



