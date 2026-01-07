#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/time.h>
// 修复socket参数类型问题
#define SOCKADDR_CAST(x) ((struct sockaddr*)(x))

#include "hw_access.h"
#include "init_47DR_PLL.h"
#include "sysmon.h"
#include "uart.h"
#include "control.h"


// 声明外部变量和常量
extern volatile uint32_t *axi_lite_base;

// 定义端口和缓冲区大小
#define PORT 7
#define BUFFER_SIZE 1024

// 全局变量
volatile int running = 1;
volatile int network_ready = 0;
char send_buffer[BUFFER_SIZE];
int server_fd = -1;
unsigned int monitor_count = 0;

// 信号处理函数，用于优雅退出
void signal_handler(int sig) {
    printf("\nReceived signal %d, shutting down gracefully...\n", sig);
    running = 0;
}

// 清理资源函数
void cleanup_resources(int socket_fd) {
    if (socket_fd >= 0) {
        close(socket_fd);
        printf("Socket %d closed\n", socket_fd);
    }
}

// 网络处理线程
void *network_thread(void *arg) {
    printf("Network thread started\n");
    network_ready = 1;

    fd_set readfds;
    struct timeval tv;

    while (running) {
        if (server_fd < 0) {
            usleep(10000);
            continue;
        }

        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        tv.tv_sec = 0;
        tv.tv_usec = 100000;

        int select_result = select(server_fd + 1, &readfds, NULL, NULL, &tv);
        if (select_result > 0 && FD_ISSET(server_fd, &readfds)) {
            struct sockaddr_in address;
            int addrlen = sizeof(address);
            int new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);

            if (new_socket >= 0) {
                printf("Client connected: %s:%d\n", inet_ntoa(address.sin_addr), ntohs(address.sin_port));

                // 持续读取命令直到客户端断开
                while (1) {
                    char buffer[BUFFER_SIZE] = {0};
                    int valread = read(new_socket, buffer, BUFFER_SIZE);
                    if (valread <= 0) {
                        // 客户端断开连接
                        break;
                    }
                    printf("Received %d bytes from client\n", valread);
                    process_command(new_socket, buffer, valread);
                }

                printf("Client disconnected: %s:%d\n", inet_ntoa(address.sin_addr), ntohs(address.sin_port));
                close(new_socket);
            }
        }
    }

    printf("Network thread exiting\n");
    return NULL;
}

// 打印应用程序头信息
void print_app_header(void) {
    printf("========================================\n");
    printf("        47DR Linux Application          \n");
    printf("========================================\n");
    printf("This application implements the 47DR\n");
    printf("functionality on Linux using standard\n");
    printf("APIs and hardware access.\n");
    printf("========================================\n\n");
}

int main() {
    struct sockaddr_in address;
    int opt = 1;
    
    print_app_header();
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    if (hw_init() < 0) {
        fprintf(stderr, "Failed to initialize hardware access\n");
        return EXIT_FAILURE;
    }
    printf(" Hardware access initialization successful\n");
    
    if (ps_sysmon_init() < 0) {
        fprintf(stderr, "Failed to initialize SysMon\n");
    } else {
        printf("SysMon initialization successful\n");
    }
    
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket creation failed");
        hw_close();
        return EXIT_FAILURE;
    }
    
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt failed");
        cleanup_resources(server_fd);
        server_fd = -1;
        hw_close();
        return EXIT_FAILURE;
    }
    
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    if (bind(server_fd, SOCKADDR_CAST(&address), sizeof(address)) < 0) {
        perror("bind failed");
        cleanup_resources(server_fd);
        server_fd = -1;
        hw_close();
        return EXIT_FAILURE;
    }
    
    if (listen(server_fd, 3) < 0) {
        perror("listen failed");
        cleanup_resources(server_fd);
        server_fd = -1;
        hw_close();
        return EXIT_FAILURE;
    }
    
    printf("TCP Server listening on port %d...\n", PORT);
    printf("Press Ctrl+C to stop the server\n");

    pthread_t network_tid;
    pthread_create(&network_tid, NULL, network_thread, NULL);

    init_47DR_PLL();

    printf("Entering main processing loop...\n");

    int sleep_cnt = 0;

    while (running) {
        if(sleep_cnt >= 2000)
        {
            sleep_cnt = 0;
            state_loop(send_buffer, BUFFER_SIZE);
        }
        else
        {
            sleep_cnt++;
            usleep(1000);
        }
    }

    pthread_cancel(network_tid);
    pthread_join(network_tid, NULL);

    printf("Exiting main loop, cleaning up...\n");
    cleanup_resources(server_fd);
    hw_close();

    printf("Application terminated successfully\n");
    return 0;
}
