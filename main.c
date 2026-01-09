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
#include "config.h"
#include "control.h"


// 声明外部变量和常量
extern volatile uint32_t *axi_lite_base;

// 定义端口和缓冲区大小
#define BUFFER_SIZE 1024

// 全局变量
volatile int running = 1;
char send_buffer[BUFFER_SIZE];
unsigned int monitor_count = 0;

// 信号处理函数，用于优雅退出
void signal_handler(int sig) {
    printf("\nReceived signal %d, shutting down gracefully...\n", sig);
    running = 0;
}

// 网络数据回调函数
void network_data_callback(int client_idx, const char *buffer, int len) {
    // 处理接收到的命令
    process_command(client_idx, buffer, len);
}

// 打印应用程序头信息
void print_app_header(void) {
    printf("========================================\n");
    printf("        47DR Linux Application          \n");
    printf("========================================\n");
    printf("This application implements the 47DR\n");
    printf("functionality on Linux using standard\n");
    printf("APIs and hardware access.\n");
    printf("Version: 1 7DR_1G_8BIT_4CH_EXPPS_1_1\n");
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
    
    // 初始化网络服务
    if (network_init() < 0) {
        perror("network_init failed");
        hw_close();
        return EXIT_FAILURE;
    }
    printf("Network module initialized\n");

    // 设置网络数据回调函数
    set_network_data_callback(network_data_callback);

    // 启动TCP服务器
    if (start_tcp_server() < 0) {
        perror("start_tcp_server failed");
        network_close();
        hw_close();
        return EXIT_FAILURE;
    }
    printf("TCP server started on port 7\n");
    printf("Press Ctrl+C to stop the server\n");

    // 检查并加载配置文件，不存在则创建默认配置
    load_and_apply_config();

    init_47DR_PLL();

    printf("Entering main processing loop...\n");

    int sleep_cnt = 0;

    while (running) {
        // 处理网络连接事件
        handle_network_connections(1); // 1ms超时
        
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

    printf("Exiting main loop, cleaning up...\n");
    // 关闭网络服务
    network_close();
    hw_close();

    printf("Application terminated successfully\n");
    return 0;
}
