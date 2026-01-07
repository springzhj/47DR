#ifndef INIT_47DR_PLL_H
#define INIT_47DR_PLL_H

#include <stddef.h> // 用于size_t类型

/**
 * @brief 初始化47DR PLL函数
 * 
 * 此函数负责初始化47DR板卡上的PLL芯片，包括LMK04832和LMX2594
 * 
 * @return int 成功返回0，失败返回-1
 */
int init_47DR_PLL(void);
// 函数声明
int led_gpio_init(void);
/**
 * @brief 系统状态循环函数，监控并显示温度、电压和QSFP速率信息
 * @param buffer 输出缓冲区
 * @param buffer_size 缓冲区大小
 * @return 成功返回写入的字符数，失败返回-1
 */
int state_loop(char *buffer, size_t buffer_size);

#endif /* INIT_47DR_PLL_H */