#ifndef UART_H
#define UART_H

#include <stdint.h>

// UART默认配置
#define DEFAULT_UART_DEVICE "/dev/ttyPS0"  // Xilinx PS UART设备路径
#define DEFAULT_BAUDRATE    115200         // 默认波特率

// UART缓冲区大小
#define UART_BUFFER_SIZE    1024

// 全局变量
extern int uart_fd;

// 函数声明

/**
 * @brief 初始化UART接口
 * @param device UART设备路径（NULL表示使用默认路径）
 * @param baudrate 波特率（0表示使用默认波特率）
 * @return 成功返回0，失败返回-1
 */
int uart_init(const char *device, uint32_t baudrate);

/**
 * @brief 配置UART参数
 * @param fd 串口文件描述符
 * @param baudrate 波特率
 * @param parity 校验位（0=无校验，1=奇校验，2=偶校验）
 * @param data_bits 数据位（5-8）
 * @param stop_bits 停止位（1或2）
 * @return 成功返回0，失败返回-1
 */
int uart_config(int fd, uint32_t baudrate, uint8_t parity, uint8_t data_bits, uint8_t stop_bits);

/**
 * @brief 从UART读取数据
 * @param buffer 接收缓冲区
 * @param len 要读取的字节数
 * @param timeout_ms 超时时间（毫秒，0表示阻塞，-1表示非阻塞）
 * @return 成功返回读取的字节数，失败返回-1
 */
int uart_read(char *buffer, int len, int timeout_ms);

/**
 * @brief 向UART发送数据
 * @param buffer 发送缓冲区
 * @param len 要发送的字节数
 * @return 成功返回发送的字节数，失败返回-1
 */
int uart_write(const char *buffer, int len);

/**
 * @brief 刷新UART缓冲区
 * @return 成功返回0，失败返回-1
 */
int uart_flush(void);

/**
 * @brief 关闭UART接口
 */
void uart_close(void);

/**
 * @brief 检查UART是否有数据可读
 * @return 有数据返回>0，无数据返回0，错误返回-1
 */
int uart_data_available(void);

#endif // UART_H