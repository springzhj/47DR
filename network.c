#include "network.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <errno.h>

// 全局变量定义
int server_socket = -1;
int client_sockets[MAX_CONNECTIONS] = {-1};
int client_count = 0;
int epoll_fd = -1;
network_callback_t data_callback = NULL; // 数据接收回调函数

// 定义epoll事件数量
#define MAX_EPOLL_EVENTS 10

/**
 * @brief 设置套接字为非阻塞模式
 * @param sock 套接字描述符
 * @return 成功返回0，失败返回-1
 */
static int set_non_blocking(int sock) {
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL");
        return -1;
    }
    
    if (fcntl(sock, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl F_SETFL");
        return -1;
    }
    
    return 0;
}

/**
 * @brief 设置数据接收回调函数
 * @param callback 回调函数指针
 */
void set_network_data_callback(network_callback_t callback) {
    data_callback = callback;
}

/**
 * @brief 初始化网络服务
 * @return 成功返回0，失败返回-1
 */
int network_init(void) {
    // 首先关闭可能存在的网络资源
    if (server_socket != -1) {
        close(server_socket);
        server_socket = -1;
    }
    
    // 关闭epoll文件描述符
    if (epoll_fd != -1) {
        close(epoll_fd);
        epoll_fd = -1;
    }
    
    // 初始化客户端套接字数组
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (client_sockets[i] != -1) {
            close(client_sockets[i]);
            client_sockets[i] = -1;
        }
    }
    client_count = 0;
    
    // 创建epoll实例
    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        perror("epoll_create1 failed");
        return -1;
    }
    
    printf("Network module initialized\n");
    return 0;
}

/**
 * @brief 启动TCP服务器
 * @return 成功返回0，失败返回-1
 */
int start_tcp_server(void) {
    struct sockaddr_in server_addr;
    struct epoll_event event;
    
    // 创建套接字
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        perror("socket creation failed");
        return -1;
    }
    
    // 设置套接字选项，允许地址重用
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt SO_REUSEADDR failed");
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    // 添加SO_REUSEPORT选项，允许多个套接字绑定到同一地址和端口
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt)) == -1) {
        perror("setsockopt SO_REUSEPORT failed (may not be supported on this system)");
        // 继续执行，SO_REUSEPORT不是所有系统都支持
    }
    // 设置发送缓冲区大小
    int sendbuf = 16384;
    if (setsockopt(server_socket, SOL_SOCKET, SO_SNDBUF, &sendbuf, sizeof(sendbuf)) == -1) {
        perror("setsockopt SO_SNDBUF failed");
    }
    // 设置接收缓冲区大小
    int recvbuf = 16384;
    if (setsockopt(server_socket, SOL_SOCKET, SO_RCVBUF, &recvbuf, sizeof(recvbuf)) == -1) {
        perror("setsockopt SO_RCVBUF failed");
    }
    // 设置发送超时
    struct timeval tv_send;
    tv_send.tv_sec = 5;
    tv_send.tv_usec = 0;
    if (setsockopt(server_socket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv_send, sizeof(tv_send)) == -1) {
        perror("setsockopt SO_SNDTIMEO failed");
    }
    // 设置接收超时
    struct timeval tv_recv;
    tv_recv.tv_sec = 5;
    tv_recv.tv_usec = 0;
    if (setsockopt(server_socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv_recv, sizeof(tv_recv)) == -1) {
        perror("setsockopt SO_RCVTIMEO failed");
    }
    
    // 设置为非阻塞模式
    if (set_non_blocking(server_socket) == -1) {
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    
    // 配置服务器地址
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;  // 监听所有接口
    server_addr.sin_port = htons(TCP_SERVER_PORT);
    
    // 绑定地址
    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind failed");
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    
    // 开始监听
    if (listen(server_socket, 5) == -1) {
        perror("listen failed");
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    
    // 将服务器套接字添加到epoll事件监听列表
    event.events = EPOLLIN | EPOLLET;  // 边缘触发模式
    event.data.fd = server_socket;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_socket, &event) == -1) {
        perror("epoll_ctl: server_socket");
        close(server_socket);
        server_socket = -1;
        return -1;
    }
    
    printf("TCP server started on port %d\n", TCP_SERVER_PORT);
    return 0;
}

/**
 * @brief 处理网络连接（基于epoll的事件驱动方式）
 * @param timeout_ms 超时时间（毫秒），0表示立即返回，-1表示无限等待
 * @return 成功返回0，失败返回-1
 */
int handle_network_connections(int timeout_ms) {
    struct epoll_event events[MAX_EPOLL_EVENTS];
    int nfds;
    
    // 等待事件发生
    nfds = epoll_wait(epoll_fd, events, MAX_EPOLL_EVENTS, timeout_ms);
    if (nfds == -1) {
        if (errno == EINTR) {
            // 被信号中断，不算错误
            return 0;
        }
        perror("epoll_wait failed");
        return -1;
    }
    
    // 处理发生的事件
    for (int i = 0; i < nfds; i++) {
        // 处理服务器套接字事件（新连接）
        if (events[i].data.fd == server_socket) {
            struct sockaddr_in client_addr;
            socklen_t client_addr_len = sizeof(client_addr);
            int new_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_len);
            
            if (new_socket == -1) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    // 所有连接都已处理
                    continue;
                }
                perror("accept failed");
                continue;
            }
            
            // 找到一个空闲的位置
            if (client_count < MAX_CONNECTIONS) {
                // 设置为非阻塞模式
                if (set_non_blocking(new_socket) == -1) {
                    close(new_socket);
                    continue;
                }
                
                // 保存新连接，优先使用最低的可用索引
                int client_idx = -1;
                for (int j = 0; j < MAX_CONNECTIONS; j++) {
                    if (client_sockets[j] == -1) {
                        client_sockets[j] = new_socket;
                        client_idx = j;
                        client_count++;
                        break;
                    }
                }
                
                if (client_idx != -1) {
                    // 将新客户端套接字添加到epoll事件监听列表
                    struct epoll_event event;
                    event.events = EPOLLIN | EPOLLET;  // 边缘触发模式
                    event.data.fd = new_socket;
                    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, new_socket, &event) == -1) {
                        perror("epoll_ctl: new_socket");
                        close_client_connection(client_idx);
                        continue;
                    }
                    
                    printf("New connection accepted from %s:%d (index: %d)\n", 
                           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), client_idx);
                }
            } else {
                // 连接已满，拒绝新连接
                printf("Connection rejected: max connections reached\n");
                close(new_socket);
            }
        } 
        // 处理客户端套接字事件（数据或断开连接）
        else {
            int client_fd = events[i].data.fd;
            int client_idx = -1;
            
            // 查找对应的客户端索引
            for (int j = 0; j < MAX_CONNECTIONS; j++) {
                if (client_sockets[j] == client_fd) {
                    client_idx = j;
                    break;
                }
            }
            
            if (client_idx == -1) {
                    // 未知的套接字，从epoll中移除
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
                    close(client_fd);
                    continue;
                }
            
            // 检查是否可读
            if (events[i].events & EPOLLIN) {
                char buffer[NET_BUFFER_SIZE];
                int bytes_read = 0;
                int total_read = 0;
                
                // 读取所有可用数据（边缘触发模式需要一次读取完）
                while ((bytes_read = recv(client_fd, buffer + total_read, NET_BUFFER_SIZE - total_read, 0)) > 0) {
                    total_read += bytes_read;
                    
                    // 如果缓冲区已满，跳出循环
                    if (total_read >= NET_BUFFER_SIZE) {
                        break;
                    }
                }
                
                if (bytes_read == 0) {
                    // 客户端关闭了连接
                    printf("Client %d disconnected\n", client_idx);
                    close_client_connection(client_idx);
                } else if (bytes_read < 0) {
                    if (errno != EAGAIN && errno != EWOULDBLOCK) {
                        // 发生错误
                        printf("Error on client %d\n", client_idx);
                        close_client_connection(client_idx);
                    }
                    // 否则只是暂时没有更多数据可读
                }
                
                // 如果成功读取到数据，调用回调函数
                if (total_read > 0 && data_callback != NULL) {
                    data_callback(client_idx, buffer, total_read);
                }
            }
        }
    }
    
    return 0;
}

/**
 * @brief 接收数据
 * @param client_idx 客户端索引
 * @param buffer 接收缓冲区
 * @param len 缓冲区长度
 * @return 成功返回接收的字节数，失败返回-1
 */
int network_recv(int client_idx, char *buffer, int len) {
    if (client_idx < 0 || client_idx >= MAX_CONNECTIONS || client_sockets[client_idx] == -1) {
        printf("Invalid client index %d for receive\n", client_idx);
        return -1;
    }
    
    int received = recv(client_sockets[client_idx], buffer, len, 0);
    if (received < 0) {
        int err_num = errno; // 保存errno值
        if (err_num != EAGAIN && err_num != EWOULDBLOCK) {
            printf("Receive failed\n");
        }
    }
    return received;
}

/**
 * @brief 发送数据
 * @param client_idx 客户端索引
 * @param buffer 发送缓冲区
 * @param len 发送长度
 * @return 成功返回发送的字节数，失败返回-1
 */
int network_send(int client_idx, const char *buffer, int len) {
    if (client_idx < 0 || client_idx >= MAX_CONNECTIONS || client_sockets[client_idx] == -1) {
        return -1;
    }
    
    int sent = send(client_sockets[client_idx], buffer, len, 0);
    if (sent < 0) {
        printf("Send failed\n");
        close_client_connection(client_idx);
    }
    return sent;
}

/**
 * @brief 关闭特定客户端连接
 * @param client_idx 客户端索引
 */
void close_client_connection(int client_idx) {
    if (client_idx >= 0 && client_idx < MAX_CONNECTIONS && client_sockets[client_idx] != -1) {
        // 从epoll中移除套接字
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_sockets[client_idx], NULL);
        close(client_sockets[client_idx]);
        client_sockets[client_idx] = -1;
        client_count--;
    }
}

/**
 * @brief 关闭网络服务
 */
void network_close(void) {
    // 关闭所有客户端连接
    for (int i = 0; i < MAX_CONNECTIONS; i++) {
        if (client_sockets[i] != -1) {
            // 从epoll中移除客户端套接字
            if (epoll_fd != -1) {
                epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_sockets[i], NULL);
            }
            close(client_sockets[i]);
            client_sockets[i] = -1;
        }
    }
    client_count = 0;
    
    // 关闭服务器套接字
    if (server_socket != -1) {
        // 从epoll中移除服务器套接字
        if (epoll_fd != -1) {
            epoll_ctl(epoll_fd, EPOLL_CTL_DEL, server_socket, NULL);
        }
        shutdown(server_socket, SHUT_RDWR);
        close(server_socket);
        server_socket = -1;
        printf("TCP server closed\n");
    }
    
    // 关闭epoll文件描述符
    if (epoll_fd != -1) {
        close(epoll_fd);
        epoll_fd = -1;
    }
    
    // 添加一个小延迟，让操作系统有时间清理资源
    usleep(200000); // 200ms
    
    printf("Network module closed\n");
}