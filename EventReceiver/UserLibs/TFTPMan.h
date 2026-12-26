/*
 * TFTPMan.h
 *
 *  Created on: 26 Dec 2026
 *      Author: boris
 */

#ifndef TFTPMAN_H_
#define TFTPMAN_H_

/*======================================================================================================================*/

#include "lwip/sockets.h"
#include "lwip/inet.h"
#include <string.h>
#include <stdint.h>

/*======================================================================================================================*/

typedef  void (*on_data_cb_def)(uint8_t *data, uint16_t len, uint16_t block);

/*======================================================================================================================*/

void Wait_for_DHCP(void); // In the future will be moved to another more sutable library.

int tftp_get_file(int *sock, struct sockaddr_in *server_addr, const char *filename, on_data_cb_def on_data_cb, uint8_t *file_data, uint32_t total_len);
int tftp_put_file(int *sock, struct sockaddr_in *server_addr, const char *filename, const uint8_t *file_data, uint32_t total_len);

void on_data_cb(uint8_t *data, uint16_t len, uint16_t block);


int OpenConnection(const char *server_ip, int *sock, struct sockaddr_in *server_addr);
int CloseConnection(int sock);

int LoadAccessRequest(const int *sock, const struct sockaddr_in *server_addr, const char *filename, uint8_t OpCode, uint8_t tx_buf[]);
int GetResponse(const int *sock, const struct sockaddr_in *from_addr, socklen_t *from_len, uint16_t *OpCode, uint8_t rx_buf[], size_t rx_size, uint16_t *BlockNum);

void SendAcknowledge(const int *sock, const struct sockaddr_in *from_addr, socklen_t from_len, uint8_t rx_buf[]);
int SendPacket(const int *sock, const struct sockaddr_in *from_addr, socklen_t from_len, uint8_t tx_buf[], uint16_t block_num, const uint8_t chunk[], uint16_t chunk_len);
int CheckAcknowledge(const int *sock, const struct sockaddr_in *from_addr, socklen_t *from_len, uint16_t *OpCode, uint16_t *AckBlock, uint8_t rx_buf[], size_t rx_size);


/*======================================================================================================================*/

#endif /* TFTPMAN_H_ */
