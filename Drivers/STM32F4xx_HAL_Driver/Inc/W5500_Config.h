#ifndef __W5500_Config_H
#define __W5500_Config_H
#include "main.h"
#include "socket.h"

#define sock_Num  0

#define _DHCP_DEBUG_
#define MY_MAX_DHCP_RETRY	3
#define DHCP_SOCKET     0
#define DNS_SOCKET      1
#define HTTP_SOCKET     2
#define SOCK_TCPS       0
#define SOCK_UDPS       1
#define PORT_TCPS       5000
#define PORT_UDPS       3000
#define MAX_HTTPSOCK    6









void W5500Init(void);
void TCP_Client_Init(void);
int Connection_Check(void);

























#endif