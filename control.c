#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/socket.h>
#include "control.h"
#include "hw_access.h"

extern char ConfigureDone;
extern uint8_t set;
extern uint8_t state_on;
extern uint8_t ddc_mode;
uint8_t board_number = 0x00;
uint16_t SendBuffer_16;
uint32_t SendBuffer_32;
// 定义缓冲区大小
extern char send_buffer[];
#define BUFFER_SIZE 1024

void process_command(int client_sock, const char *buffer, int len) {
    // 立即打印接收到的原始数据，便于调试
    printf("[DEBUG] Received command: ");
    for (int i = 0; i < len && i < 16; i++) {
        printf("%02X ", (unsigned char)buffer[i]);
    }
    printf("\n[DEBUG] Command length: %d bytes\n", len);
    char echo_buffer[64];
    uint8_t n_qsfp = 0;
    // 检查是否为帧格式命令 - 使用unsigned char类型转换确保正确比较
    if (len >= 2 && (unsigned char)buffer[0] == CMD_FLAG) {
        const uint8_t *cmd = (const uint8_t *)buffer;
        unsigned char cmd_type = cmd[1];
        printf("Processing frame command: 0x%02X\n", cmd_type);
        
        switch (cmd_type) {
             case ETHERNET_SET_DONE :
				set = 1;
				printf("Ethernet configuration completed.\r\n");
				sprintf(echo_buffer, "Ethernet configuration completed.\r\n");
				send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				break;
		    case RESET :
		    	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF000*4,0);
		    	set = 0;
		    	printf("Reconfigure Ethernet Parameters...\r\n");
				sprintf(echo_buffer, "Reconfigure Ethernet Parameters...\r\n");
				send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				return;
		    case COUNT_MAX :
		    	uint16_t count = (*(cmd+2) << 8) | *(cmd+3);
		    	if(count % 8 != 0)
		    	{
		    		printf("The number must be a multiple of 8.\r\n");
					sprintf(echo_buffer, "The number must be a multiple of 8.\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
		    	}
		    	else if(count < 56)
		    	{
		    		printf("The number must be greater than 55.\r\n");
					sprintf(echo_buffer, "The number must be greater than 55.\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
		    	}
		    	else
		    	{
		    		hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF003*4,(count<<3));
		    		printf("Set the number of sampling points to %d.\r\n", count);
					sprintf(echo_buffer, "Set the number of sampling points to %d.\r\n", count);
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
		    	}
				break;
			case WORK :
				if(*(cmd+2) == 0x11)
				{
					n_qsfp = 0x03;
					sprintf(echo_buffer, "\r\nQSFP 1 data is being sent!\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
					printf(echo_buffer);
					sprintf(echo_buffer, "\r\nQSFP 2 data is being sent!\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
					printf(echo_buffer);

				}
				else if(*(cmd+2) == 0x01)
				{
					n_qsfp = 0x01;
					sprintf(echo_buffer, "\r\nQSFP2 data is being sent!\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
					printf(echo_buffer);
				}
				else if(*(cmd+2) == 0x10)
				{
					n_qsfp = 0x02;
					sprintf(echo_buffer, "\r\nQSFP1 data is being sent!\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
					printf(echo_buffer);
				}
				else if(*(cmd+2) == 0x00)
				{
					n_qsfp = 0x00;
					sprintf(echo_buffer, "\r\nData has stopped sending!\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
					printf(echo_buffer);
				}
				else
				{
					n_qsfp = n_qsfp;
					sprintf(echo_buffer, "\r\nCMD error!\r\n");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
					printf(echo_buffer);
				}
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, n_qsfp);
				break;
			case STOP :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 0);
				printf("\r\nData has stopped sending!");
				sprintf(echo_buffer, "\r\nData has stopped sending!\r\n");
				send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				break;
			case CONTROL_BIT :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF002 * 4, *(cmd+2));
				printf("\r\nData has been scaled down by a factor of %d!", (0x0002 << *(cmd+2)));
				sprintf(echo_buffer, "\r\nData has been scaled down by a factor of %d!\r\n", (0x0002 << *(cmd+2)));
				send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				break;
			case ETHERNET_LOCAL_IP_0 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_32  = (*(cmd+2) << 24) | (*(cmd+3) << 16) | (*(cmd+4) << 8) | *(cmd+5);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8005 * 4, SendBuffer_32);
					printf("QSFP 1 local IP:   %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					sprintf(echo_buffer, "QSFP 1 local IP:   %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;

			case ETHERNET_LOCAL_PORT_0 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_16  = (*(cmd+2) << 8) | *(cmd+3);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8004 * 4, SendBuffer_16);
					printf("QSFP 1 local PORT: %04d\r\n", SendBuffer_16);
					sprintf(echo_buffer, "QSFP 1 local PORT: %04d\r\n", SendBuffer_16);
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_LOCAL_MAC_0 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_16  = (*(cmd+2) << 8) | *(cmd+3);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8007 * 4, SendBuffer_16);
					SendBuffer_32  = (*(cmd+4) << 24) | (*(cmd+5) << 16) | (*(cmd+6) << 8) | *(cmd+7);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8006 * 4, SendBuffer_32);
					printf("QSFP 1 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5), *(cmd+6), *(cmd+7));
					sprintf(echo_buffer, "QSFP 1 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5), *(cmd+6), *(cmd+7));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_DEST_IP_0 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_32  = (*(cmd+2) << 24) | (*(cmd+3) << 16) | (*(cmd+4) << 8) | *(cmd+5);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8009 * 4, SendBuffer_32);
					printf("QSFP 1 dest IP:    %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					sprintf(echo_buffer, "QSFP 1 dest IP:    %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_DEST_PORT_0 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_16  = (*(cmd+2) << 8) | *(cmd+3);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8008 * 4, SendBuffer_16);
					printf("QSFP 1 dest PORT:  %04d\r\n", SendBuffer_16);
					sprintf(echo_buffer, "QSFP 1 dest PORT:  %04d\r\n", SendBuffer_16);
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_GATEWAY_IP_0 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_32  = (*(cmd+2) << 24) | (*(cmd+3) << 16) | (*(cmd+4) << 8) | *(cmd+5);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800A * 4, SendBuffer_32);
					printf("QSFP 1 gateway IP: %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					sprintf(echo_buffer, "QSFP 1 gateway IP: %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_LOCAL_IP_1 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_32  = (*(cmd+2) << 24) | (*(cmd+3) << 16) | (*(cmd+4) << 8) | *(cmd+5);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8015 * 4, SendBuffer_32);
					printf("QSFP 2 local IP:   %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					sprintf(echo_buffer, "QSFP 2 local IP:   %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_LOCAL_PORT_1 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_16  = (*(cmd+2) << 8) | *(cmd+3);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8014 * 4, SendBuffer_16);
					printf("QSFP 2 local PORT: %04d\r\n", SendBuffer_16);
					sprintf(echo_buffer, "QSFP 2 local PORT: %04d\r\n", SendBuffer_16);
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_LOCAL_MAC_1 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_16  = (*(cmd+2) << 8) | *(cmd+3);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8017 * 4, SendBuffer_16);
					SendBuffer_32  = (*(cmd+4) << 24) | (*(cmd+5) << 16) | (*(cmd+6) << 8) | *(cmd+7);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8016 * 4, SendBuffer_32);
					printf("QSFP 2 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5), *(cmd+6), *(cmd+7));
					sprintf(echo_buffer, "QSFP 2 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5), *(cmd+6), *(cmd+7));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_DEST_IP_1 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_32  = (*(cmd+2) << 24) | (*(cmd+3) << 16) | (*(cmd+4) << 8) | *(cmd+5);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8019 * 4, SendBuffer_32);
					printf("QSFP 2 dest IP:    %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					sprintf(echo_buffer, "QSFP 2 dest IP:    %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_DEST_PORT_1 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_16  = (*(cmd+2) << 8) | *(cmd+3);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8018 * 4, SendBuffer_16);
					printf("QSFP 2 dest PORT:  %04d\r\n", SendBuffer_16);
					sprintf(echo_buffer, "QSFP 2 dest PORT:  %04d\r\n", SendBuffer_16);
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			case ETHERNET_GATEWAY_IP_1 :
				if(ConfigureDone)
				{
					printf("Ethernet settings have been configured.");
					sprintf(echo_buffer, "Ethernet settings have been configured.");
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				else
				{
					SendBuffer_32  = (*(cmd+2) << 24) | (*(cmd+3) << 16) | (*(cmd+4) << 8) | *(cmd+5);
					hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801A * 4, SendBuffer_32);
					printf("QSFP 2 gateway IP: %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					sprintf(echo_buffer, "QSFP 2 gateway IP: %d.%d.%d.%d\r\n", *(cmd+2), *(cmd+3), *(cmd+4), *(cmd+5));
					send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				}
				break;
			default :
				printf("CMD error!\r\n");
				sprintf(echo_buffer, "CMD error!\r\n");
				send(client_sock, echo_buffer, strlen(echo_buffer), 0);
				break;
        }
    } else {
        snprintf(send_buffer, BUFFER_SIZE, "\r\nInvalid command format\r\n");
        printf("%s", send_buffer);
        if (send(client_sock, send_buffer, strlen(send_buffer), 0) < 0) {
            perror("Failed to send response");
            return;
        }
    }
}


// UART命令处理函数
#define RECV_BUFFER_SIZE 256
uint8_t RecvBuffer[RECV_BUFFER_SIZE];

void uart_0_process(void) {
    if (RecvBuffer[0] == CMD_FLAG) {
        switch (RecvBuffer[1]){
		    case ETHERNET_SET_DONE :
				set = 1;
				printf("Ethernet is being Configured......\r\n");
				break;
			case WORK :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 1);
				printf("Data is being sent!\r\n");
				break;
			case STOP :
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0xF001 * 4, 0);
				printf("Data has stopped sending!\r\n");
				break;
			case ETHERNET_LOCAL_IP_0 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8005 * 4, SendBuffer_32);
				printf("QSFP 1 local IP:   %d.%d.%d.%d\r\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5]);
				break;
			case ETHERNET_LOCAL_PORT_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8004 * 4, SendBuffer_16);
				printf("QSFP 1 local PORT: %04d\r\n", SendBuffer_16);
				break;
			case ETHERNET_LOCAL_MAC_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8007 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8006 * 4, SendBuffer_32);
				printf("QSFP 1 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5], RecvBuffer[6], RecvBuffer[7]);
				break;
			case ETHERNET_DEST_IP_0 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8009 * 4, SendBuffer_32);
				printf("QSFP 1 dest IP:    %d.%d.%d.%d\r\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5]);
				break;
			case ETHERNET_DEST_PORT_0 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8008 * 4, SendBuffer_16);
				printf("QSFP 1 dest PORT:  %04d\r\n", SendBuffer_16);
				break;
			case ETHERNET_GATEWAY_IP_0 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800A * 4, SendBuffer_32);
				printf("QSFP 1 gateway IP: %d.%d.%d.%d\r\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5]);
				break;
			case ETHERNET_LOCAL_IP_1 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8015 * 4, SendBuffer_32);
				printf("QSFP 2 local IP:   %d.%d.%d.%d\r\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5]);
				break;
			case ETHERNET_LOCAL_PORT_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8014 * 4, SendBuffer_16);
				printf("QSFP 2 local PORT: %04d\r\n", SendBuffer_16);
				break;
			case ETHERNET_LOCAL_MAC_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8017 * 4, SendBuffer_16);
				SendBuffer_32  = (RecvBuffer[4] << 24) | (RecvBuffer[5] << 16) | (RecvBuffer[6] << 8) | RecvBuffer[7];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8016 * 4, SendBuffer_32);
				printf("QSFP 2 local MAC:  %02hX:%02hX:%02hX:%02hX:%02hX:%02hX\r\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5], RecvBuffer[6], RecvBuffer[7]);
				break;
			case ETHERNET_DEST_IP_1 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8019 * 4, SendBuffer_32);
				printf("QSFP 2 dest IP:    %d.%d.%d.%d\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5]);
				break;
			case ETHERNET_DEST_PORT_1 :
				SendBuffer_16  = (RecvBuffer[2] << 8) | RecvBuffer[3];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8018 * 4, SendBuffer_16);
				printf("QSFP 2 dest PORT:  %04d\n", SendBuffer_16);
				break;
			case ETHERNET_GATEWAY_IP_1 :
				SendBuffer_32  = (RecvBuffer[2] << 24) | (RecvBuffer[3] << 16) | (RecvBuffer[4] << 8) | RecvBuffer[5];
				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801A * 4, SendBuffer_32);
				printf("QSFP 2 gateway IP: %d.%d.%d.%d\n", RecvBuffer[2], RecvBuffer[3], RecvBuffer[4], RecvBuffer[5]);
				break;
			default :
				printf("CMD error!\n");
				break;
		}
    }
}