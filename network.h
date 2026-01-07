#ifndef NETWORK_H
#define NETWORK_H

#include <stdint.h>
#include <stdio.h>
#include <netinet/in.h>

// 服务器端口定义
#define TCP_SERVER_PORT 7

// 最大连接数
#define MAX_CONNECTIONS 5

// 缓冲区大小
#define NET_BUFFER_SIZE 1024

// 回调函数类型定义
typedef void (*network_callback_t)(int client_idx, const char *buffer, int len);

// 全局变量
extern int server_socket;
extern int client_sockets[MAX_CONNECTIONS];
extern int client_count;
extern int epoll_fd; // epoll文件描述符

// 函数声明

/**
 * @brief 初始化网络服务
 * @return 成功返回0，失败返回-1
 */
int network_init(void);

/**
 * @brief 启动TCP服务器
 * @return 成功返回0，失败返回-1
 */
int start_tcp_server(void);

/**
 * @brief 处理网络连接（基于epoll的事件驱动方式）
 * @param timeout_ms 超时时间（毫秒），0表示立即返回，-1表示无限等待
 * @return 成功返回0，失败返回-1
 */
int handle_network_connections(int timeout_ms);

/**
 * @brief 设置网络数据回调函数
 * @param callback 回调函数指针
 */
void set_network_data_callback(network_callback_t callback);

/**
 * @brief 接收数据
 * @param client_idx 客户端索引
 * @param buffer 接收缓冲区
 * @param len 缓冲区长度
 * @return 成功返回接收的字节数，失败返回-1
 */
int network_recv(int client_idx, char *buffer, int len);

/**
 * @brief 发送数据
 * @param client_idx 客户端索引
 * @param buffer 发送缓冲区
 * @param len 发送长度
 * @return 成功返回发送的字节数，失败返回-1
 */
int network_send(int client_idx, const char *buffer, int len);

/**
 * @brief 关闭网络服务
 */
void network_close(void);

/**
 * @brief 关闭特定客户端连接
 * @param client_idx 客户端索引
 */
void close_client_connection(int client_idx);
#endif // NETWORK_H