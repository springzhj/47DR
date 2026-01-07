#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include "hw_access.h"

// 全局变量定义
int axi_lite_fd = -1;
volatile uint32_t *axi_lite_base = NULL;

/**
 * @brief 初始化硬件访问接口
 * @return 成功返回0，失败返回-1
 */
int hw_init(void) {
    printf("=== 初始化AXI Lite硬件访问 ===\n");
    printf("目标地址: 0x%08X\n", BASE_ADDR_32BIT);
    printf("映射大小: 0x%X bytes\n", AXI_LITE_MAP_SIZE);
    
    // 打开设备文件
    printf("打开/dev/mem...\n");
    axi_lite_fd = open(DEV_MEM_PATH, O_RDWR | O_SYNC);
    if (axi_lite_fd < 0) {
        perror("Error opening /dev/mem");
        printf("Please run with root privileges\n");
        return -1;
    }
    printf("/dev/mem opened successfully\n");
    
    // Linux平台下的mmap实现
    printf("Mapping memory...\n");
    void *map_result = mmap(NULL, AXI_LITE_MAP_SIZE, PROT_READ | PROT_WRITE,
                          MAP_SHARED, axi_lite_fd, (off_t)(BASE_ADDR_32BIT));
    
    // 检查映射是否成功
    if (map_result == MAP_FAILED) {
        perror("Memory mapping failed");
        close(axi_lite_fd);
        axi_lite_fd = -1;
        axi_lite_base = NULL;
        return -1;
    }
    
    axi_lite_base = (volatile uint32_t *)map_result;
    printf("Memory mapped successfully\n");
    printf("Virtual address: %p\n", axi_lite_base);
    printf("内存映射成功: 物理地址 0x%08X -> 虚拟地址 %p\n", BASE_ADDR_32BIT, axi_lite_base);
    
    return 0;
}

/**
 * @brief 关闭硬件访问接口
 */
void hw_close(void) {
    // 检查是否已初始化
    if (axi_lite_base != NULL) {
        printf("Unmapping memory...\n");
        munmap((void *)axi_lite_base, AXI_LITE_MAP_SIZE);
        axi_lite_base = NULL;
    }
    
    if (axi_lite_fd >= 0) {
        printf("Closing device file...\n");
        close(axi_lite_fd);
        axi_lite_fd = -1;
    }
    printf("Hardware access closed successfully\n");
}

