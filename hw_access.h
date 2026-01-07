#ifndef HW_ACCESS_H
#define HW_ACCESS_H

#include <stdint.h>
#include <stdio.h>

// 设备路径定义
#define DEV_MEM_PATH "/dev/mem"

// 基地址定义
#define BASE_ADDR_32BIT 0xA0040000  
#define BASE_ADDR_64BIT BASE_ADDR_32BIT  // 统一使用32位地址
#define AXI_LITE_MAP_SIZE 0x40000      // 256KB映射空间

// 条件定义，避免重定义警告
#ifndef XPAR_AXI_LITE2USER_ZMM_0_BASEADDR
#define XPAR_AXI_LITE2USER_ZMM_0_BASEADDR 0xA0040000
#endif
#define AXI_LITE_BASE_ADDR       BASE_ADDR_32BIT  // AXI Lite接口基地址
#define AXI_LITE2USER_BASE_ADDR  (BASE_ADDR_32BIT + 0x1000)  // AXI Lite to User基地址

// 全局变量声明
extern int axi_lite_fd;              // 文件描述符
extern volatile uint32_t *axi_lite_base;  // 映射后的虚拟地址（32位指针类型）

// 函数声明
int hw_init(void);                   // 初始化硬件访问
void hw_close(void);                 // 关闭硬件访问

// 寄存器读写内联函数
static inline uint32_t hw_read32(uint64_t addr) {
    // 错误检查
    if (axi_lite_base == NULL) {
        printf("Error: Hardware not initialized\n");
        return 0;
    }
    
    // 计算偏移量
    uint32_t offset;
    if (addr < AXI_LITE_MAP_SIZE) {
        // 如果值小于映射大小，视为偏移量
        offset = (uint32_t)addr;
    } else {
        // 否则视为完整地址，计算偏移量
        offset = (uint32_t)(addr - XPAR_AXI_LITE2USER_ZMM_0_BASEADDR);
    }
    
    if (offset >= AXI_LITE_MAP_SIZE) {
        printf("Error: Offset 0x%x out of mapped range\n", offset);
        return 0;
    }
    
    // 执行实际的硬件访问
    return axi_lite_base[offset / 4];  // 使用数组索引方式访问，自动按4字节对齐
}

static inline void hw_write32(uint64_t addr, uint32_t value) {
    // 错误检查
    if (axi_lite_base == NULL) {
        printf("Error: Hardware not initialized\n");
        return;
    }
    
    // 计算偏移量
    uint32_t offset;
    if (addr < AXI_LITE_MAP_SIZE) {
        // 如果值小于映射大小，视为偏移量
        offset = (uint32_t)addr;
    } else {
        // 否则视为完整地址，计算偏移量
        offset = (uint32_t)(addr - XPAR_AXI_LITE2USER_ZMM_0_BASEADDR);
    }
    
    if (offset >= AXI_LITE_MAP_SIZE) {
        printf("Error: Offset 0x%x out of mapped range\n", offset);
        return;
    }
    
    // 执行实际的硬件访问
    axi_lite_base[offset / 4] = value;  // 使用数组索引方式访问，自动按4字节对齐
}

#endif // HW_ACCESS_H