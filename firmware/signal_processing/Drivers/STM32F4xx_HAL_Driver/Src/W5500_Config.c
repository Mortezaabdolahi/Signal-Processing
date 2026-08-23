#include "W5500_Config.h"
#include "wizchip_conf.h"
#include "stdbool.h"
#include "stdio.h"
#include "string.h"
#include "cmsis_os.h"
#include "w5500.h"
extern  SPI_HandleTypeDef hspi2;
extern UART_HandleTypeDef huart1;

volatile bool ip_assigned = false;
wiz_NetInfo net_info = {
    .mac  = { 0x0c, 0x29, 0xab, 0x7c, 0x00, 0x01 },
		.ip = {192,168,6,204 },
		.gw = {192,168,6,1  },
		.sn = {255,255,255,0 },
		.dns = {0,0,0,0},
    .dhcp = NETINFO_STATIC
		//

};

uint8_t server_ip[4]={192,168,6,100};
uint16_t server_port=50000;
uint16_t local_port=40000;
uint8_t tx_buffer[]= "Hello Word\r\n";
int is_connected=0;









void wizchipSelect(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
}

void wizchipUnselect(void) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
}

void wizchipReadBurst(uint8_t* buff, uint16_t len) {
    HAL_SPI_Receive(&hspi2, buff, len, HAL_MAX_DELAY);
}

void wizchipWriteBurst(uint8_t* buff, uint16_t len) {
    HAL_SPI_Transmit(&hspi2, buff, len, HAL_MAX_DELAY);
}

uint8_t wizchipReadByte(void) {
    uint8_t byte;
    wizchipReadBurst(&byte, sizeof(byte));
    return byte;
}

void wizchipWriteByte(uint8_t byte) {
    wizchipWriteBurst(&byte, sizeof(byte));
}

void Callback_IPAssigned(void) {
    ip_assigned = true;
}

void Callback_IPConflict(void) {
    ip_assigned = false;
}


void W5500Init() {

    // Register W5500 callbacks
    reg_wizchip_cs_cbfunc(wizchipSelect, wizchipUnselect);
    reg_wizchip_spi_cbfunc(wizchipReadByte, wizchipWriteByte);
    reg_wizchip_spiburst_cbfunc(wizchipReadBurst, wizchipWriteBurst);

    uint8_t rx_tx_buff_sizes[] = {2, 2, 2, 2, 2, 2, 2, 2};
    wizchip_init(rx_tx_buff_sizes, rx_tx_buff_sizes);

    // set MAC address before using DHCP
    setSHAR(net_info.mac);
   

    wizchip_setnetinfo(&net_info);
}









void TCP_Client_Init(void)
{
	
	char uart_msg[64];
	int8_t sock_status,conn_status;
	sock_status = getSn_SR(sock_Num);
	if(sock_status != SOCK_CLOSED)
	{
		sprintf(uart_msg,"socket %d not closed ,closing...\r\n",sock_Num);
		HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
    close(sock_Num);
		HAL_Delay(100);		
	}
	
	if(socket(sock_Num,Sn_MR_TCP,local_port,SF_TCP_NODELAY)!= sock_Num)
	{
		sprintf(uart_msg,"socket create FAILED\r\n");
		HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
		return;
	}
	sprintf(uart_msg,"socket create OK\r\n");
	HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
	
	sprintf(uart_msg,"connecting to %d.%d.%d.%d:%d\r\n",server_ip[0],server_ip[1],server_ip[2],server_ip[3],server_port);
	HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
	
	
  conn_status=connect(sock_Num,server_ip,server_port);
	if(conn_status != SOCK_OK)
	{
		sprintf(uart_msg,"Connect FAILED (%d)\r\n",conn_status);
	HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
		close(sock_Num);
		return;
		
	}
	
	uint32_t timeout=HAL_GetTick();
	while(getSn_SR(sock_Num) != SOCK_ESTABLISHED)
	{
		if(HAL_GetTick() - timeout > 3000)
		{
				sprintf(uart_msg,"Timeout waiting for sock_establed\r\n");
	      HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
			close(sock_Num);
			return;
			
		}
		
		
		
	}
	sprintf(uart_msg,"TCP Connected Successfuly\r\n");
	      HAL_UART_Transmit(&huart1,(uint8_t *)uart_msg,sizeof(uart_msg),1000);
	
	
	

	
	
	
}
int Connection_Check(void)
{
uint8_t TCP_Status= getSn_SR(sock_Num);
	
	switch(TCP_Status)
	{
		case SOCK_ESTABLISHED:
			return 1;
		
		case SOCK_CLOSE_WAIT:
			close(sock_Num);
		  return 0;
		
		case SOCK_CLOSED:
			socket(sock_Num,Sn_MR_TCP,local_port,SF_TCP_NODELAY);
		if(connect(sock_Num,server_ip,server_port)== SOCK_OK)
		{
			return 1;
		}
		return 0;
		
		default :
			return 0;
	}
	
}



