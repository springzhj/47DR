#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>

//软重启和重新加载的命令
#define REBOOT					 0xF0
#define SHOW_CONFIG				 0xF1

// 命令宏定义
#define CMD_FLAG				 0xA5
#define WORK        			 0x01
#define STOP        			 0x02
#define COUNT_MAX				 0x03
#define CONTROL_BIT				 0x04
#define ARP_MAC_ON				 0X0C//
#define ARP_MAC_OFF				 0X0D//
#define ETHERNET_SET_DONE		 0x0E
#define RESET					 0x1F

// 以太网参数配置 - 组0 (0x20 ~ 0x26)
#define ETHERNET_LOCAL_IP_0      0x20
#define ETHERNET_LOCAL_PORT_0    0x21
#define ETHERNET_LOCAL_MAC_0     0x22
#define ETHERNET_DEST_IP_0       0x23
#define ETHERNET_DEST_PORT_0     0x24
#define ETHERNET_DEST_MAC_0      0x25
#define ETHERNET_GATEWAY_IP_0    0x26

// 以太网参数配置 - 组1 (0x30 ~ 0x36)
#define ETHERNET_LOCAL_IP_1      0x30
#define ETHERNET_LOCAL_PORT_1    0x31
#define ETHERNET_LOCAL_MAC_1     0x32
#define ETHERNET_DEST_IP_1       0x33
#define ETHERNET_DEST_PORT_1     0x34
#define ETHERNET_DEST_MAC_1      0x35
#define ETHERNET_GATEWAY_IP_1    0x36

// 外部变量声明
extern char ConfigureDone;

// 函数声明
void process_command(int client_sock, const char *buffer, int len);
void uart_0_process(void);

#endif /* CONTROL_H */