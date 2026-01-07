#include "uart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <errno.h>

// 全局变量定义
int uart_fd = -1;

/**
 * @brief 初始化UART接口
 * @param device UART设备路径（NULL表示使用默认路径）
 * @param baudrate 波特率（0表示使用默认波特率）
 * @return 成功返回0，失败返回-1
 */
int uart_init(const char *device, uint32_t baudrate) {
    // 使用默认设备路径如果未指定
    const char *uart_device = (device != NULL) ? device : DEFAULT_UART_DEVICE;
    uint32_t uart_baudrate = (baudrate != 0) ? baudrate : DEFAULT_BAUDRATE;
    
    // 打开串口设备
    uart_fd = open(uart_device, O_RDWR | O_NOCTTY);
    if (uart_fd == -1) {
        perror("Failed to open UART device");
        printf("Error opening %s\n", uart_device);
        return -1;
    }
    
    // 检查设备是否为终端设备
    if (!isatty(uart_fd)) {
        printf("Error: %s is not a terminal device\n", uart_device);
        close(uart_fd);
        uart_fd = -1;
        return -1;
    }
    
    // 配置UART参数
    if (uart_config(uart_fd, uart_baudrate, 0, 8, 1) == -1) {
        printf("Failed to configure UART\n");
        close(uart_fd);
        uart_fd = -1;
        return -1;
    }
    
    // 清空输入输出缓冲区
    if (uart_flush() == -1) {
        printf("Warning: Failed to flush UART buffers\n");
    }
    
    printf("UART initialized: %s at %d bps\n", uart_device, uart_baudrate);
    return 0;
}

/**
 * @brief 配置UART参数
 * @param fd 串口文件描述符
 * @param baudrate 波特率
 * @param parity 校验位（0=无校验，1=奇校验，2=偶校验）
 * @param data_bits 数据位（5-8）
 * @param stop_bits 停止位（1或2）
 * @return 成功返回0，失败返回-1
 */
int uart_config(int fd, uint32_t baudrate, uint8_t parity, uint8_t data_bits, uint8_t stop_bits) {
    struct termios tty;
    speed_t speed;
    
    // 清空termios结构体
    memset(&tty, 0, sizeof(tty));
    
    // 获取当前配置
    if (tcgetattr(fd, &tty) != 0) {
        perror("Failed to get terminal attributes");
        return -1;
    }
    
    // 设置波特率
    switch (baudrate) {
        case 9600:   speed = B9600;   break;
        case 19200:  speed = B19200;  break;
        case 38400:  speed = B38400;  break;
        case 57600:  speed = B57600;  break;
        case 115200: speed = B115200; break;
        case 230400: speed = B230400; break;
        case 460800: speed = B460800; break;
        case 921600: speed = B921600; break;
        default:     speed = B115200; printf("Warning: Unsupported baudrate, using 115200\n");
    }
    
    cfsetospeed(&tty, speed);
    cfsetispeed(&tty, speed);
    
    // 设置数据位
    tty.c_cflag &= ~CSIZE;  // 清除数据位设置
    switch (data_bits) {
        case 5: tty.c_cflag |= CS5; break;
        case 6: tty.c_cflag |= CS6; break;
        case 7: tty.c_cflag |= CS7; break;
        case 8: tty.c_cflag |= CS8; break;
        default: tty.c_cflag |= CS8; printf("Warning: Invalid data bits, using 8\n");
    }
    
    // 设置校验位
    tty.c_cflag &= ~PARENB;  // 清除校验位设置
    tty.c_iflag &= ~(INPCK | ISTRIP);
    
    if (parity == 1) {  // 奇校验
        tty.c_cflag |= PARENB;
        tty.c_cflag |= PARODD;
        tty.c_iflag |= INPCK | ISTRIP;
    } else if (parity == 2) {  // 偶校验
        tty.c_cflag |= PARENB;
        tty.c_cflag &= ~PARODD;
        tty.c_iflag |= INPCK | ISTRIP;
    }
    
    // 设置停止位
    if (stop_bits == 2) {
        tty.c_cflag |= CSTOPB;
    } else {
        tty.c_cflag &= ~CSTOPB;
    }
    
    // 其他设置：无硬件流控，启用接收
    tty.c_cflag |= CLOCAL | CREAD;
    tty.c_cflag &= ~CRTSCTS;
    
    // 禁用软件流控
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    
    // 原始输入输出模式
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_oflag &= ~OPOST;
    
    // 设置最小读取字符数和超时时间
    tty.c_cc[VMIN] = 0;   // 非阻塞模式下不等待最小字符数
    tty.c_cc[VTIME] = 0;  // 不使用定时器
    
    // 应用新配置
    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("Failed to set terminal attributes");
        return -1;
    }
    
    return 0;
}

/**
 * @brief 从UART读取数据
 * @param buffer 接收缓冲区
 * @param len 要读取的字节数
 * @param timeout_ms 超时时间（毫秒，0表示阻塞，-1表示非阻塞）
 * @return 成功返回读取的字节数，失败返回-1
 */
int uart_read(char *buffer, int len, int timeout_ms) {
    if (uart_fd == -1) {
        printf("Error: UART not initialized\n");
        return -1;
    }
    
    if (timeout_ms > 0) {
        // 使用select实现超时读取
        fd_set read_fds;
        struct timeval timeout;
        
        FD_ZERO(&read_fds);
        FD_SET(uart_fd, &read_fds);
        
        timeout.tv_sec = timeout_ms / 1000;
        timeout.tv_usec = (timeout_ms % 1000) * 1000;
        
        int ret = select(uart_fd + 1, &read_fds, NULL, NULL, &timeout);
        if (ret == -1) {
            perror("select failed");
            return -1;
        } else if (ret == 0) {
            // 超时
            return 0;
        }
        // 有数据可读
    } else if (timeout_ms == -1) {
        // 非阻塞读取，先检查是否有数据
        int bytes_available = 0;
        if (ioctl(uart_fd, FIONREAD, &bytes_available) == -1) {
            perror("ioctl FIONREAD failed");
            return -1;
        }
        if (bytes_available == 0) {
            return 0;
        }
    }
    
    // 执行读取
    int bytes_read = read(uart_fd, buffer, len);
    if (bytes_read == -1) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("read failed");
            return -1;
        }
        return 0;  // 非阻塞模式下没有数据可读
    }
    
    return bytes_read;
}

/**
 * @brief 向UART发送数据
 * @param buffer 发送缓冲区
 * @param len 要发送的字节数
 * @return 成功返回发送的字节数，失败返回-1
 */
int uart_write(const char *buffer, int len) {
    if (uart_fd == -1) {
        printf("Error: UART not initialized\n");
        return -1;
    }
    
    int bytes_written = write(uart_fd, buffer, len);
    if (bytes_written == -1) {
        perror("write failed");
        return -1;
    }
    
    return bytes_written;
}

/**
 * @brief 刷新UART缓冲区
 * @return 成功返回0，失败返回-1
 */
int uart_flush(void) {
    if (uart_fd == -1) {
        printf("Error: UART not initialized\n");
        return -1;
    }
    
    if (tcflush(uart_fd, TCIOFLUSH) != 0) {
        perror("tcflush failed");
        return -1;
    }
    
    return 0;
}

/**
 * @brief 关闭UART接口
 */
void uart_close(void) {
    if (uart_fd != -1) {
        close(uart_fd);
        uart_fd = -1;
        printf("UART closed\n");
    }
}

/**
 * @brief 检查UART是否有数据可读
 * @return 有数据返回>0，无数据返回0，错误返回-1
 */
int uart_data_available(void) {
    if (uart_fd == -1) {
        printf("Error: UART not initialized\n");
        return -1;
    }
    
    int bytes_available = 0;
    if (ioctl(uart_fd, FIONREAD, &bytes_available) == -1) {
        perror("ioctl FIONREAD failed");
        return -1;
    }
    
    return bytes_available;
}