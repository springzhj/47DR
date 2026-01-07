#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include "xrfdc.h"
#include "xrfdc_mts.h"
#include "xparameters.h"
#include "hw_access.h"
#include "sysmon.h"
#include "uart.h"
#include "network.h"
#include <sys/time.h>

static XRFdc RFdcInst;
// 添加必要的类型定义
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed int s32;

// mmap IO函数声明
int mmap_open(unsigned int BaseAddr, unsigned int Size);
void mmap_close();

// 变量定义
char ConfigureDone = 0;
u8 set = 0x00;
// I2C设备路径
#define I2C_DEVICE "/dev/i2c-0"

// PCA9535 I/O扩展器地址
#define I2C_ADDR_PCA9535_1 0x21
#define I2C_ADDR_PCA9535_2 0x22
// 错误码定义
#define I2C_SUCCESS 0
#define I2C_ERROR_OPEN -1
#define I2C_ERROR_SET_ADDR -2
#define I2C_ERROR_WRITE -3
#define I2C_ERROR_READ -4
// PCA9535寄存器定义
#define PCA9535_REG_CONFIG_PORT0   0x06
#define PCA9535_REG_CONFIG_PORT1   0x07
#define PCA9535_REG_OUTPUT_PORT0   0x02
#define PCA9535_REG_OUTPUT_PORT1   0x03
/**
 * @brief 打开I2C设备
 * @return 成功返回文件描述符，失败返回负数错误码
 */
int i2c_open(void) {
    int fd;
    
    // 打开I2C设备
    fd = open(I2C_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("Failed to open I2C device");
        printf("Error: You may need root privileges\n");
        return I2C_ERROR_OPEN;
    }
    
    return fd;
}

/**
 * @brief 关闭I2C设备
 * @param fd I2C设备文件描述符
 */
void i2c_close(int fd) {
    if (fd >= 0) {
        close(fd);
    }
}

/**
 * @brief 向I2C设备写入一个寄存器值
 * @param fd I2C设备文件描述符
 * @param dev_addr 设备地址
 * @param reg 寄存器地址
 * @param value 要写入的值
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_write_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t value) {
    uint8_t buffer[2] = {reg, value};
    
    // 设置I2C从设备地址
    if (ioctl(fd, I2C_SLAVE, dev_addr) < 0) {
        perror("Failed to set I2C device address");
        return I2C_ERROR_SET_ADDR;
    }
    
    // 写入数据
    if (write(fd, buffer, 2) != 2) {
        perror("Failed to write to I2C device");
        return I2C_ERROR_WRITE;
    }
    
    // 等待总线空闲
    usleep(1000);  // 简单的延迟，确保总线操作完成
    
    return I2C_SUCCESS;
}

/**
 * @brief 从I2C设备读取一个寄存器值
 * @param fd I2C设备文件描述符
 * @param dev_addr 设备地址
 * @param reg 寄存器地址
 * @param value 读取值的指针
 * @return 成功返回0，失败返回负数错误码
 */
int i2c_read_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t *value) {
    // 设置I2C从设备地址
    if (ioctl(fd, I2C_SLAVE, dev_addr) < 0) {
        perror("Failed to set I2C device address");
        return I2C_ERROR_SET_ADDR;
    }
    
    // 先写入要读取的寄存器地址
    if (write(fd, &reg, 1) != 1) {
        perror("Failed to write register address");
        return I2C_ERROR_WRITE;
    }
    
    // 然后读取寄存器值
    if (read(fd, value, 1) != 1) {
        perror("Failed to read from I2C device");
        return I2C_ERROR_READ;
    }
    
    return I2C_SUCCESS;
}
// 向I2C设备写入寄存器值的函数
int linux_i2c_write_reg(int fd, uint8_t dev_addr, uint8_t reg, uint8_t value) {
    uint8_t buffer[2] = {reg, value};
    
    // 设置I2C从设备地址
    if (ioctl(fd, I2C_SLAVE, dev_addr) < 0) {
        printf("[INIT_PLL] Failed to set I2C device address 0x%02X\n", dev_addr);
        return -1;
    }
    
    // 写入数据
    if (write(fd, buffer, 2) != 2) {
        printf("[INIT_PLL] Failed to write to I2C device 0x%02X\n", dev_addr);
        return -1;
    }
    
    return 0;
}

// 初始化PCA9535 I2C设备函数
int i2c_configure_pca9535(void) {
    int fd;
    int ret;
    
    printf("Configuring PCA9535 via I2C...\n");
    
    // 打开I2C设备
    fd = i2c_open();
    if (fd < 0) {
        printf("Error: Failed to open I2C device\n");
        return fd;
    }
    
    // 配置PCA9535_1寄存器
    
    // 配置寄存器0x06 = 0x00
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_CONFIG_PORT0, 0x00);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x06\n");
        i2c_close(fd);
        return ret;
    }
    
    // 配置寄存器0x07 = 0x00
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_CONFIG_PORT1, 0x00);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x07\n");
        i2c_close(fd);
        return ret;
    }
    
    // 配置寄存器0x02 = 0xAF
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_OUTPUT_PORT0, 0xAF);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x02\n");
        i2c_close(fd);
        return ret;
    }
    
    // 配置寄存器0x03 = 0xFF
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_OUTPUT_PORT1, 0xFF);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x03\n");
        i2c_close(fd);
        return ret;
    }
    // 配置寄存器0x06 = 0xFF
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_CONFIG_PORT0, 0xFF);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x06\n");
        i2c_close(fd);
        return ret;
    }
    // 配置寄存器0x07 = 0x00
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_CONFIG_PORT1, 0x00);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x07\n");
        i2c_close(fd);
        return ret;
    }
	// 配置寄存器0x03 = 0xFF
    ret = i2c_write_reg(fd, I2C_ADDR_PCA9535_1, PCA9535_REG_OUTPUT_PORT1, 0xFF);
    if (ret != I2C_SUCCESS) {
        printf("Error: Failed to write to PCA9535 register 0x03\n");
        i2c_close(fd);
        return ret;
    }
    // 关闭I2C设备
    i2c_close(fd);
    
    sleep(1);
    sleep(1);
    sleep(1);
    
    printf("PCA9535 configuration completed successfully\n");
    return I2C_SUCCESS;
}

int init_rfdc(void) {
    int Status;
    char send_buffer[256];
    
    XRFdc_Config* RFdcConfigPtr;
    XRFdc* RFdcInstPtr = &RFdcInst;
    int tile, block;
    
    printf("[INIT_PLL] Initializing RFDC controller...\n");
    
    u32 ret;
    ret = mmap_open(XPAR_XRFDC_0_BASEADDR, XPAR_XRFDC_0_HIGHADDR);
    if (ret < 0)
    {
        printf("[INIT_PLL] RFDC MEM can't be opened!\n");
        return -1;
    }else{
        printf("[INIT_PLL] RFDC MEM opened successfully\n");
    }
    
    RFdcConfigPtr = XRFdc_LookupConfig(XPAR_XRFDC_0_DEVICE_ID);
    if (RFdcConfigPtr == NULL) {
        sprintf(send_buffer, "Failed to init RFdc driver\r\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        return -1;
    }else{
        sprintf(send_buffer, "\r\nSilicon Revision: %d\r\n\n", XPAR_XRFDC_0_Silicon_Revision);
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    
    Status = XRFdc_CfgInitialize(RFdcInstPtr, RFdcConfigPtr);
    if (Status != XRFDC_SUCCESS) {
        sprintf(send_buffer, "Failed to init RFdc controller\r\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
        return -1;
    }else{
        sprintf(send_buffer, "The RFDC controller is initialized.\r\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    
    XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, 0);
    XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, 1);
    XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, 2);
    XRFdc_StartUp(RFdcInstPtr, XRFDC_DAC_TILE, 3);
    
    XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 0);
    XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 1);
    XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 2);
    XRFdc_StartUp(RFdcInstPtr, XRFDC_ADC_TILE, 3);
    
    XRFdc_Mixer_Settings Get_DAC_Mixer_Settings, Get_ADC_Mixer_Settings;
    
    for(tile = 0; tile < 4; tile++)
    {
        u32 DAC_Enable;
        
        if (tile == 0) {
            DAC_Enable = XPAR_XRFDC_0_DAC0_Enable;
        } else if (tile == 1) {
            DAC_Enable = XPAR_XRFDC_0_DAC1_Enable;
        } else if (tile == 2) {
            DAC_Enable = XPAR_XRFDC_0_DAC2_Enable;
        } else {
            DAC_Enable = XPAR_XRFDC_0_DAC3_Enable;
        }
        
        if (!DAC_Enable) {
            printf("DAC Tile %d is disabled, skipping\n", tile);
            continue;
        }
        
        XRFdc_Reset(RFdcInstPtr, XRFDC_DAC_TILE, tile);
        Status = XRFdc_DynamicPLLConfig(RFdcInstPtr, XRFDC_DAC_TILE, tile, XRFDC_INTERNAL_PLL_CLK, 600, 4800);
        if(Status)
        {
            sprintf(send_buffer, "FAILED to configure DAC PLL %d\n\r", tile);
            printf("%s", send_buffer);
            network_send(0, send_buffer, strlen(send_buffer));
            return Status;
        }
        for(block = 0; block < 2; block++)
        {
            XRFdc_GetMixerSettings(RFdcInstPtr, XRFDC_DAC_TILE, tile, block, &Get_DAC_Mixer_Settings);
            Get_DAC_Mixer_Settings.FineMixerScale = XRFDC_MIXER_SCALE_AUTO;
            Get_DAC_Mixer_Settings.EventSource = XRFDC_EVNT_SRC_SYSREF;
            XRFdc_SetMixerSettings(RFdcInstPtr, XRFDC_DAC_TILE, tile, block, &Get_DAC_Mixer_Settings);
            XRFdc_SetNyquistZone(RFdcInstPtr, XRFDC_DAC_TILE, tile, block, XRFDC_ODD_NYQUIST_ZONE);
            XRFdc_UpdateEvent(RFdcInstPtr, XRFDC_DAC_TILE, tile, block, XRFDC_EVNT_SRC_SYSREF);
        }
    }
    
    for(tile = 0; tile < 4; tile++)
    {
        XRFdc_Reset(RFdcInstPtr, XRFDC_ADC_TILE, tile);
        Status = XRFdc_DynamicPLLConfig(RFdcInstPtr, XRFDC_ADC_TILE, tile, XRFDC_INTERNAL_PLL_CLK, 600, 4800);
        if(Status)
        {
            sprintf(send_buffer, "FAILED to configure ADC PLL %d\n\r", tile);
            printf("%s", send_buffer);
            network_send(0, send_buffer, strlen(send_buffer));
            return Status;
        }
        for(block = 0; block < 2; block++)
        {
            XRFdc_GetMixerSettings(RFdcInstPtr, XRFDC_ADC_TILE, tile, block, &Get_ADC_Mixer_Settings);
            Get_ADC_Mixer_Settings.FineMixerScale = XRFDC_MIXER_SCALE_AUTO;
            Get_ADC_Mixer_Settings.EventSource = XRFDC_EVNT_SRC_SYSREF;
            XRFdc_SetMixerSettings(RFdcInstPtr, XRFDC_ADC_TILE, tile, block, &Get_ADC_Mixer_Settings);
            XRFdc_SetNyquistZone(RFdcInstPtr, XRFDC_ADC_TILE, tile, block, XRFDC_ODD_NYQUIST_ZONE);
            XRFdc_UpdateEvent(RFdcInstPtr, XRFDC_ADC_TILE, tile, block, XRFDC_EVNT_SRC_SYSREF);
        }
    }
    
    XRFdc_MultiConverter_Sync_Config DAC_Sync_Config, ADC_Sync_Config;
    u32 status_dac, status_adc, factor, ii;
    int PLL_CodesPtr[4] = {0,0,0,0};
    int T1_CodesPtr[4] = {0,0,0,0};
    
    XRFdc_MultiConverter_Init(&DAC_Sync_Config, PLL_CodesPtr, T1_CodesPtr);
    DAC_Sync_Config.Tiles = 0xE;
    DAC_Sync_Config.SysRef_Enable = 1;
    DAC_Sync_Config.Target_Latency = -1;
    status_dac = XRFdc_MultiConverter_Sync(RFdcInstPtr, XRFDC_DAC_TILE, &DAC_Sync_Config);
    if(status_dac == XRFDC_MTS_OK){
        sprintf(send_buffer, "INFO : DAC Multi-Tile-Sync completed successfully\r\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }else{
        sprintf(send_buffer, "ERROR : DAC Multi-Tile-Sync did not complete successfully. Error code is %u\r\n", status_dac);
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    
    XRFdc_MultiConverter_Init(&ADC_Sync_Config, PLL_CodesPtr, T1_CodesPtr);
    ADC_Sync_Config.Tiles = 0xF;
    ADC_Sync_Config.SysRef_Enable = 1;
    ADC_Sync_Config.Target_Latency = -1;
    status_adc = XRFdc_MultiConverter_Sync(RFdcInstPtr, XRFDC_ADC_TILE, &ADC_Sync_Config);
    if(status_adc == XRFDC_MTS_OK){
        sprintf(send_buffer, "INFO : ADC Multi-Tile-Sync completed successfully\r\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }else{
        sprintf(send_buffer, "ERROR : ADC Multi-Tile-Sync did not complete successfully. Error code is %u\r\n", status_adc);
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    
    sprintf(send_buffer, "\n\n=== Multi-Tile Sync Report ===\r\n");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    for(ii = 0; ii < 4; ii++)
    {
        if((1<<ii) & DAC_Sync_Config.Tiles) {
            XRFdc_GetInterpolationFactor(RFdcInstPtr, ii, 0, &factor);
            sprintf(send_buffer, "DAC%d: Latency(T1) =%3d, Adjusted Delay Offset(T%d) =%3d\r\n", 
                    ii, DAC_Sync_Config.Latency[ii], factor, DAC_Sync_Config.Offset[ii]);
            printf("%s", send_buffer);
            network_send(0, send_buffer, strlen(send_buffer));
        }
    }
    for(ii = 0; ii < 4; ii++)
    {
        if((1<<ii) & ADC_Sync_Config.Tiles) {
            XRFdc_GetDecimationFactor(RFdcInstPtr, ii, 0, &factor);
            sprintf(send_buffer, "ADC%d: Latency(T1) =%3d, Adjusted Delay Offset(T%d) =%3d\r\n", 
                    ii, ADC_Sync_Config.Latency[ii], factor, ADC_Sync_Config.Offset[ii]);
            printf("%s", send_buffer);
            network_send(0, send_buffer, strlen(send_buffer));
        }
    }
    
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF000*4,1);
    for(u8 delay_cnt = 0; delay_cnt < 10; delay_cnt++)
    {
        usleep(1000000);
    }
    
    sprintf(send_buffer, "\r\nInitialization completed!\r\n");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    ConfigureDone = 1;
    
    mmap_close();
    
    return 0;
}


// LMK04832寄存器配置
#define LMK04828_TBL_EXT_SIZE 61

// 全局变量
// static int qsfp28_initialized = 0; // 暂未使用
int sysmon_initialized = 0; // 系统监控器初始化标志

struct lmk_reg_s {
    unsigned char addr;
    unsigned char data;
};

// LMX2594 SPI control macros
#define Read_cmd  0x80
#define Write_cmd 0x00

#define LMX2594_0_SCLK_low()  hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2001*4,0)
#define LMX2594_0_SCLK_high() hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2001*4,1)
#define LMX2594_0_SDIO_low()  hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2002*4,0)
#define LMX2594_0_SDIO_high() hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2002*4,1)
#define LMX2594_0_CS_low()    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2003*4,0)
#define LMX2594_0_CS_high()   hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2003*4,1)


#define LMX2594_1_SCLK_low()  hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3001*4,0)
#define LMX2594_1_SCLK_high() hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3001*4,1)
#define LMX2594_1_SDIO_low()  hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3002*4,0)
#define LMX2594_1_SDIO_high() hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3002*4,1)
#define LMX2594_1_CS_low()    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3003*4,0)
#define LMX2594_1_CS_high()   hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x3003*4,1)

// LMK04832 SPI control macros
#define	LMK04832_A_RESET_HIGH()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1000*4,1)
#define	LMK04832_A_RESET_LOW()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1000*4,0)
#define	LMK04832_A_SYNC_HIGH()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1001*4,1)
#define	LMK04832_A_SYNC_LOW()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1001*4,0)
#define	LMK04832_A_CS_HIGH()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1002*4,1)
#define	LMK04832_A_CS_LOW()				hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1002*4,0)
#define	LMK04832_A_SCLK_HIGH()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1003*4,1)
#define	LMK04832_A_SCLK_LOW()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1003*4,0)
#define	LMK04832_A_SDIO_HIGH()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1004*4,1)
#define	LMK04832_A_SDIO_LOW()			hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x1004*4,0)

// LED控制宏定义（Linux环境适配 - sysfs GPIO接口）
// 根据用户提供的信息：gpiochip1基地址334，相对偏移量LED_RUN=35，LED_ERR=33
// 系统GPIO编号 = 基地址 + 相对偏移量
#define GPIO_LED_RUN 369 // 334 + 35
#define GPIO_LED_ERR 367 // 334 + 33

// LED控制宏
#define Led_open()				do { int __attribute__((unused)) ret = system("echo 1 > /sys/class/gpio/gpio369/value"); } while(0)
#define Led_close()				do { int __attribute__((unused)) ret = system("echo 0 > /sys/class/gpio/gpio369/value"); } while(0)
#define Led_err_on()			do { int __attribute__((unused)) ret = system("echo 1 > /sys/class/gpio/gpio367/value"); } while(0)
#define Led_err_off()			do { int __attribute__((unused)) ret = system("echo 0 > /sys/class/gpio/gpio367/value"); } while(0)
#define	QSFP28_UDP_TX_bps_update()		{hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF004*4,1);usleep(1);hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0xF004*4,0);usleep(1);}
#define	QSFP28_1_UDP_TX_bps_L()			(hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2001*4))
#define	QSFP28_1_UDP_TX_bps_H()			(hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2000*4))
#define	QSFP28_2_UDP_TX_bps_L()			(hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2003*4))
#define	QSFP28_2_UDP_TX_bps_H()			(hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR+0x2002*4))

/**
 * @brief 初始化LED GPIO
 * 
 * 导出GPIO并设置为输出模式，用于控制LED_RUN和LED_ERR
 * 
 * @return int 0表示成功，非0表示失败
 */
int led_gpio_init(void)
{
    printf("[GPIO] Initializing LED GPIOs...\n");
    
    // 导出GPIO 369 (LED_RUN)
    printf("[GPIO] Exporting GPIO %d (LED_RUN)...\n", GPIO_LED_RUN);
    { int __attribute__((unused)) ret = system("echo 369 > /sys/class/gpio/export 2>/dev/null"); }
    usleep(10000); // 等待导出完成
    
    // 设置GPIO 369为输出方向
    printf("[GPIO] Setting GPIO %d as output...\n", GPIO_LED_RUN);
    { int __attribute__((unused)) ret = system("echo out > /sys/class/gpio/gpio369/direction"); }
    usleep(10000);
    
    // 导出GPIO 367 (LED_ERR)
    printf("[GPIO] Exporting GPIO %d (LED_ERR)...\n", GPIO_LED_ERR);
    { int __attribute__((unused)) ret = system("echo 367 > /sys/class/gpio/export 2>/dev/null"); }
    usleep(10000);
    
    // 设置GPIO 367为输出方向
    printf("[GPIO] Setting GPIO %d as output...\n", GPIO_LED_ERR);
    { int __attribute__((unused)) ret = system("echo out > /sys/class/gpio/gpio367/direction"); }
    usleep(10000);
    
    // 初始化LED状态（关闭LED）
    printf("[GPIO] Initializing LED states...\n");
    Led_close();
    Led_err_off();
    
    printf("[GPIO] LED GPIOs initialized successfully!\n");
    return 0;
}



// LMX2594 AD channel SPI write function
uint32_t lmx2594_AD_spi_reg_write(uint32_t data)
{
    u32 i;
    u32 data_temp;
    data_temp = data;
    LMX2594_0_CS_low();
    usleep(1);
    for(i = 0; i < 24; i++)
    {
        if(data_temp & 0x800000)
            LMX2594_0_SDIO_high();
        else
            LMX2594_0_SDIO_low();
        data_temp <<= 1;
        usleep(1);
        LMX2594_0_SCLK_low();
        usleep(1);
        LMX2594_0_SCLK_high();
        usleep(1);
    }
    LMX2594_0_CS_high();
    return 1;
}

// LMX2594 AD channel SPI read function
uint16_t lmx2594_AD_spi_reg_read(uint8_t addr)
{
    u8 i;
    u8 data_temp;
    u16 data = 0;
    u32 temp;
    data_temp = Read_cmd | addr;
    LMX2594_0_CS_low();

    for(i = 0; i < 8; i++)
    {
        if(data_temp & 0x80)
            LMX2594_0_SDIO_high();
        else
            LMX2594_0_SDIO_low();
        data_temp <<= 1;
        usleep(1);
        LMX2594_0_SCLK_low();
        usleep(1);
        LMX2594_0_SCLK_high();
        usleep(1);
    }
    for(i = 0; i < 16; i++)
    {
        LMX2594_0_SCLK_high();
        usleep(1);
        data <<= 1;
        LMX2594_0_SCLK_low();
        usleep(1);
        temp = hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x200F*4);
        if(temp)
            data |= 0x0001;
        else
            data &= 0xfffe;
        usleep(1);
    }
    LMX2594_0_CS_high();

    return data;
}

// LMX2594 DA channel SPI write function
uint32_t lmx2594_DA_spi_reg_write(uint32_t data)
{
    u32 i;
    u32 data_temp;
    data_temp = Write_cmd | data;
    LMX2594_1_CS_low();
    usleep(1);
    for(i = 0; i < 24; i++)
    {
        if(data_temp & 0x800000)
            LMX2594_1_SDIO_high();
        else
            LMX2594_1_SDIO_low();
        data_temp <<= 1;
        usleep(1);
        LMX2594_1_SCLK_low();
        usleep(1);
        LMX2594_1_SCLK_high();
        usleep(1);
    }
    LMX2594_1_SCLK_low();
    usleep(1);
    LMX2594_1_CS_high();
    return 1;
}

// LMX2594 DA channel SPI read function
uint16_t lmx2594_DA_spi_reg_read(uint8_t addr)
{
    u8 i;
    u8 data_temp;
    u16 data = 0;
    u32 temp;
    data_temp = Read_cmd | addr;
    LMX2594_1_CS_low();

    for(i = 0; i < 8; i++)
    {
        if(data_temp & 0x80)
            LMX2594_1_SDIO_high();
        else
            LMX2594_1_SDIO_low();
        data_temp <<= 1;
        usleep(1);
        LMX2594_1_SCLK_low();
        usleep(1);
        LMX2594_1_SCLK_high();
        usleep(1);
    }
    for(i = 0; i < 16; i++)
    {
        LMX2594_1_SCLK_high();
        usleep(1);
        data <<= 1;
        LMX2594_1_SCLK_low();
        usleep(1);
        temp = hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x300F*4);
        if(temp)
            data |= 0x0001;
        else
            data &= 0xfffe;
        usleep(1);
    }
    LMX2594_1_CS_high();

    return data;
}

// LMK04832 SPI写函数
static void LMK04832_A_write_spi_24bit(uint32_t data)
{
    int i;
    data &= 0x7FFFFFFF;
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x1005*4, 1);
    LMK04832_A_SCLK_LOW();
    LMK04832_A_CS_LOW();
    
    for (i = 0; i < 24; i++)
    {
        if (data & 0x800000)
            LMK04832_A_SDIO_HIGH();
        else
            LMK04832_A_SDIO_LOW();
        
        LMK04832_A_SCLK_LOW();
        usleep(1);
        LMK04832_A_SCLK_HIGH();
        usleep(1);
        data <<= 1;
    }
    
    LMK04832_A_SCLK_LOW();
    LMK04832_A_CS_HIGH();
    usleep(10);
}

// LMK04832 SPI read function
static uint8_t LMK04832_A_read_spi_24bit(uint16_t addr)
{
    uint16_t i,j;
    uint16_t data_temp;
    uint8_t data;
    uint32_t temp;
    data_temp=0x8000|addr;
    
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x1005*4, 1);
    LMK04832_A_SCLK_LOW();
    LMK04832_A_CS_LOW();

    // Send read command and address
    for(i = 0; i < 16; i++)
    {
        if(data_temp & 0x8000)
            LMK04832_A_SDIO_HIGH();
        else
            LMK04832_A_SDIO_LOW();
        
        data_temp <<= 1;
        usleep(1);
        LMK04832_A_SCLK_LOW();
        usleep(1);
        LMK04832_A_SCLK_HIGH();
        usleep(1);
    }
    
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x1005*4, 0);
    usleep(1);
    for(i = 0; i < 8; i++)
    {
        LMK04832_A_SCLK_LOW();
        usleep(1);
        data <<= 1;
        LMK04832_A_SCLK_HIGH();
        temp = hw_read32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x100F*4);
        if(temp)
            data |= 0x01;
        else
            data &= 0xFE;
        usleep(1);
    }
    
    LMK04832_A_SCLK_LOW();
    LMK04832_A_CS_HIGH();
    usleep(10);

    return data;
}

uint32_t LMK04828_TBL[] =
{
		0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x000463,
		0x0005D1,
		0x000670,
		0x000C51,
		0x000D04,
		0x010004,
		0x01010A,
		0x010200,
		0x010340,
		0x010400,
		0x010500,
		0x010601,
		0x010705,
		0x010804,
		0x01090A,
		0x010A00,
		0x010B40,
		0x010C00,
		0x010D00,
		0x010E01,
		0x010F55,
		0x011019,
		0x01110A,
		0x011200,
		0x011340,
		0x011420,
		0x011500,
		0x011601,
		0x011755,
		0x011819,
		0x01190A,
		0x011A00,
		0x011B40,
		0x011C00,
		0x011D00,
		0x011E01,
		0x011F50,
		0x012004,
		0x01210A,
		0x012200,
		0x012340,
		0x012400,
		0x012500,
		0x012601,
		0x012755,
		0x012804,
		0x01290A,
		0x012A00,
		0x012B40,
		0x012C00,
		0x012D00,
		0x012E01,
		0x012F55,
		0x013004,
		0x01310A,
		0x013200,
		0x013360,
		0x013400,
		0x013500,
		0x013601,
		0x013705,
		0x013800,
		0x013903,
		0x013A00,
		0x013BFA,
		0x013C00,
		0x013D08,
		0x013E03,
		0x013F09,
		0x014003,
		0x014100,
		0x014200,
		0x014310,
		0x0144FF,
		0x014500,
		0x014608,
		0x01470A,
		0x014802,
		0x014942,
		0x014A03,
		0x014B06,
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015001,
		0x015102,
		0x015200,
		0x015300,
		0x01540A,
		0x015500,
		0x01560A,
		0x015700,
		0x01580A,
		0x015900,
		0x015A64,
		0x015BD4,
		0x015C20,
		0x015D00,
		0x015E1E,
		0x015F0B,
		0x016000,
		0x016101,
		0x0162AC,
		0x016300,
		0x016400,
		0x016505,
		0x016958,
		0x016A20,
		0x016B00,
		0x016C00,
		0x016D00,
		0x016E13,
		0x017310,
		0x017700,
		0x018200,
		0x018300,
		0x016600,
		0x016700,
		0x016805,
		0x055500		
};

uint32_t LMK04828_TBL_EXT[] =
{
        0x000090,
		0x000010,
		0x000200,
		0x000306,
		0x000463,
		0x0005D1,
		0x000670,
		0x000C51,
		0x000D04,
		0x010004,
		0x01010A,
		0x010200,
		0x010340,
		0x010400,
		0x010500,
		0x010601,
		0x010705,
		0x010804,
		0x01090A,
		0x010A00,
		0x010B40,
		0x010C00,
		0x010D00,
		0x010E01,
		0x010F55,
		0x011019,
		0x01110A,
		0x011200,
		0x011340,
		0x011420,
		0x011500,
		0x011601,
		0x011755,
		0x011819,
		0x01190A,
		0x011A00,
		0x011B40,
		0x011C00,
		0x011D00,
		0x011E01,
		0x011F50,
		0x012004,
		0x01210A,
		0x012200,
		0x012340,
		0x012400,
		0x012500,
		0x012601,
		0x012755,
		0x012804,
		0x01290A,
		0x012A00,
		0x012B40,
		0x012C00,
		0x012D00,
		0x012E01,
		0x012F55,
		0x013004,
		0x01310A,
		0x013200,
		0x013360,
		0x013400,
		0x013500,
		0x013601,
		0x013705,
		0x013800,
		0x013903,
		0x013A01,
		0x013B00,
		0x013C00,
		0x013D08,
		0x013E03,
		0x013F09,
		0x014003,
		0x014100,
		0x014200,
		0x014310,
		0x0144FF,
		0x014500,
		0x014608,
		0x01471A,
		0x014802,
		0x014942,
		0x014A03,
		0x014B06,
		0x014C00,
		0x014D00,
		0x014EC0,
		0x014F7F,
		0x015001,
		0x015102,
		0x015200,
		0x015300,
		0x01540A,
		0x015500,
		0x01560A,
		0x015700,
		0x01580A,
		0x015900,
		0x015A64,
		0x015BD4,
		0x015C20,
		0x015D00,
		0x015E1E,
		0x015F0B,
		0x016000,
		0x016101,
		0x0162AC,
		0x016300,
		0x016400,
		0x016505,
		0x016600,
		0x016700,
		0x016958,
		0x016A20,
		0x016B00,
		0x016E13,
		0x017310,
		0x017700,
		0x018200,
		0x018300,
		0x016600,
		0x016700,
		0x01680A,
		0x016805,
        0x055500
};
uint32_t LMK04828_Config_EXT()
{
	uint32_t jj;
	uint32_t LMK04832_pll_lock1;
	uint32_t temp;
	uint32_t length;
	char send_buffer[128];
    length=sizeof(LMK04828_TBL_EXT)/sizeof(LMK04828_TBL_EXT[0]);
	for(jj=0;jj<length;jj++)
	{
		LMK04832_A_write_spi_24bit(LMK04828_TBL_EXT[jj]);
	}
	usleep(200000);
    LMK04832_A_write_spi_24bit(0x014310);
    LMK04832_A_write_spi_24bit(0x010200);
    LMK04832_A_write_spi_24bit(0x0144FE);
    LMK04832_A_write_spi_24bit(0x010A00);
    LMK04832_A_write_spi_24bit(0x0144FC);
    LMK04832_A_write_spi_24bit(0x010A00);
    LMK04832_A_write_spi_24bit(0x0144FC);
    LMK04832_A_write_spi_24bit(0x011200);
    LMK04832_A_write_spi_24bit(0x0144F8);
    LMK04832_A_write_spi_24bit(0x011200);
    LMK04832_A_write_spi_24bit(0x0144F8);
    LMK04832_A_write_spi_24bit(0x011A00);
    LMK04832_A_write_spi_24bit(0x0144F0);
    LMK04832_A_write_spi_24bit(0x012200);
    LMK04832_A_write_spi_24bit(0x0144E0);
    LMK04832_A_write_spi_24bit(0x012200);
    LMK04832_A_write_spi_24bit(0x0144E0);
    LMK04832_A_write_spi_24bit(0x012A00);
    LMK04832_A_write_spi_24bit(0x0144C0);
    LMK04832_A_write_spi_24bit(0x012A00);
    LMK04832_A_write_spi_24bit(0x0144C0);
    LMK04832_A_write_spi_24bit(0x013200);
    LMK04832_A_write_spi_24bit(0x014480);
    LMK04832_A_write_spi_24bit(0x014001);
    LMK04832_A_write_spi_24bit(0x014400);
    LMK04832_A_write_spi_24bit(0x013900);
    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x014331);
    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x011420);
    LMK04832_A_write_spi_24bit(0x013400);
    LMK04832_A_write_spi_24bit(0x014401);
    LMK04832_A_write_spi_24bit(0x014403);
    LMK04832_A_write_spi_24bit(0x014403);
    LMK04832_A_write_spi_24bit(0x014407);
    LMK04832_A_write_spi_24bit(0x014407);
    LMK04832_A_write_spi_24bit(0x01440F);
    LMK04832_A_write_spi_24bit(0x01441F);
    LMK04832_A_write_spi_24bit(0x01441F);
    LMK04832_A_write_spi_24bit(0x01443F);
    LMK04832_A_write_spi_24bit(0x01443F);
    LMK04832_A_write_spi_24bit(0x01447F);
    LMK04832_A_write_spi_24bit(0x0144FF);
    LMK04832_A_write_spi_24bit(0x014310);
    LMK04832_A_write_spi_24bit(0x013903);
    LMK04832_A_write_spi_24bit(0x014001);
	usleep(200000);
	LMK04832_A_write_spi_24bit(0x000000);
	LMK04832_pll_lock1=LMK04832_A_read_spi_24bit(0x0183);
    if((LMK04832_pll_lock1&0x04)==0x04)
    {
    	sprintf(send_buffer, "LMK04828 EXT PLL1 Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    	temp=1;
    }
    else
    {
    	sprintf(send_buffer, "LMK04828 EXT PLL1 not Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    	temp=0;
    }
    if((LMK04832_pll_lock1&0x01)==0x01)
    {
    	sprintf(send_buffer, "LMK04828 PLL2 Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    else
    {
    	sprintf(send_buffer, "LMK04828 PLL2 not Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    return temp;
}

uint32_t LMK04828_Config_INT(){
	uint32_t jj;
	uint32_t LMK04832_pll_lock1;
	uint32_t length;
	char send_buffer[128];
    length=sizeof(LMK04828_TBL)/sizeof(LMK04828_TBL[0]);
	for(jj=0;jj<length;jj++)
	{

		LMK04832_A_write_spi_24bit(LMK04828_TBL[jj]);
	}
	usleep(200000);
    LMK04832_A_write_spi_24bit(0x014310);
    LMK04832_A_write_spi_24bit(0x010200);
    LMK04832_A_write_spi_24bit(0x0144FE);
    LMK04832_A_write_spi_24bit(0x010A00);
    LMK04832_A_write_spi_24bit(0x0144FC);
    LMK04832_A_write_spi_24bit(0x010A00);
    LMK04832_A_write_spi_24bit(0x0144FC);
    LMK04832_A_write_spi_24bit(0x011200);
    LMK04832_A_write_spi_24bit(0x0144F8);
    LMK04832_A_write_spi_24bit(0x011200);
    LMK04832_A_write_spi_24bit(0x0144F8);
    LMK04832_A_write_spi_24bit(0x011A00);
    LMK04832_A_write_spi_24bit(0x0144F0);
    LMK04832_A_write_spi_24bit(0x012200);
    LMK04832_A_write_spi_24bit(0x0144E0);
    LMK04832_A_write_spi_24bit(0x012200);
    LMK04832_A_write_spi_24bit(0x0144E0);
    LMK04832_A_write_spi_24bit(0x012A00);
    LMK04832_A_write_spi_24bit(0x0144C0);
    LMK04832_A_write_spi_24bit(0x012A00);
    LMK04832_A_write_spi_24bit(0x0144C0);
    LMK04832_A_write_spi_24bit(0x013200);
    LMK04832_A_write_spi_24bit(0x014480);
    LMK04832_A_write_spi_24bit(0x014001);
    LMK04832_A_write_spi_24bit(0x014400);
    LMK04832_A_write_spi_24bit(0x013900);
    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x014331);
    LMK04832_A_write_spi_24bit(0x014311);
    LMK04832_A_write_spi_24bit(0x011420);
    LMK04832_A_write_spi_24bit(0x013400);
    LMK04832_A_write_spi_24bit(0x014401);
    LMK04832_A_write_spi_24bit(0x014403);
    LMK04832_A_write_spi_24bit(0x014403);
    LMK04832_A_write_spi_24bit(0x014407);
    LMK04832_A_write_spi_24bit(0x014407);
    LMK04832_A_write_spi_24bit(0x01440F);
    LMK04832_A_write_spi_24bit(0x01441F);
    LMK04832_A_write_spi_24bit(0x01441F);
    LMK04832_A_write_spi_24bit(0x01443F);
    LMK04832_A_write_spi_24bit(0x01443F);
    LMK04832_A_write_spi_24bit(0x01447F);
    LMK04832_A_write_spi_24bit(0x0144FF);
    LMK04832_A_write_spi_24bit(0x014310);
    LMK04832_A_write_spi_24bit(0x013903);
    LMK04832_A_write_spi_24bit(0x014001);
	usleep(200000);
	LMK04832_A_write_spi_24bit(0x000000);
	LMK04832_pll_lock1=LMK04832_A_read_spi_24bit(0x0183);
    if((LMK04832_pll_lock1&0x04)==0x04)
    {
    	sprintf(send_buffer, "LMK04828 INT PLL1 Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    else
    {
    	sprintf(send_buffer, "LMK04828 INT PLL1 not Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    if((LMK04832_pll_lock1&0x01)==0x01)
    {
    	sprintf(send_buffer, "LMK04828 PLL2 Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    else
    {
    	sprintf(send_buffer, "LMK04828 PLL2 not Locked!\n");
		printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
    }
    return LMK04832_pll_lock1;
}

// ps_sysmon_init function is now implemented in sysmon.c to avoid duplicate definition

int SysMonPsuFractionToInt(float FloatNum)
{
    float Temp;

    Temp = FloatNum;
    if (FloatNum < 0) {
        Temp = -(FloatNum);
    }

    return( ((int)((Temp -(float)((int)Temp)) * (1000.0f))));
}

// 系统监控器初始化函数
// 初始化PLL函数
int init_47DR_PLL(void)
{
    char send_buffer[256];
    int cnt = 0;
    printf("[INIT_PLL] Start initializing 47DR PLL...\n");
    uint16_t SendBuffer_16;
    uint32_t SendBuffer_32;
    uint32_t EXT_FLAG;
    // 设置QSFP本地IP (192.168.10.100)
    SendBuffer_32=0xC0A80A64;
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8005*4, SendBuffer_32);
    sprintf(send_buffer, "QSFP 1 local IP:   192.168.10.100\n");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 设置本地端口 (1001)
    SendBuffer_16=1001;
    hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8004*4, SendBuffer_16);
    sprintf(send_buffer, "QSFP 1 local PORT: 1001\n");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 设置本地MAC地址 (02:10:11:D0:E0:30)
    SendBuffer_16  = 0x0210;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8007 * 4, SendBuffer_16);
	SendBuffer_32  = 0x11D0E030;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8006 * 4, SendBuffer_32);
    sprintf(send_buffer, "QSFP 1 local MAC:  02:10:11:D0:E0:30\n");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 设置目标IP (192.168.10.10)
	SendBuffer_32  = 0xC0A800a;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8009 * 4, SendBuffer_32);
	sprintf(send_buffer, "QSFP 1 dest IP:    192.168.10.10\n\r");
    printf("%s",send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));
    
    SendBuffer_16  = 8001;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8008 * 4, SendBuffer_16);
	sprintf(send_buffer, "QSFP 1 dest PORT:  8001\n\r");
    printf("%s",send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));    



	SendBuffer_32  = 0xC0A86401;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x800A * 4, SendBuffer_32);
	sprintf(send_buffer, "QSFP 1 gateway IP: 192.168.10.1\n\r");
    printf("%s",send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));


	printf("\n");
	SendBuffer_32 = 0xC0A80a0a;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8015 * 4, SendBuffer_32);
	sprintf(send_buffer, "QSFP 2 local IP:   192.168.10.10\n\r");
    printf("%s", send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));

	SendBuffer_16  = 8001;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8014 * 4, SendBuffer_16);
	sprintf(send_buffer, "QSFP 2 local PORT: 8001\n\r");
    printf("%s", send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));

	SendBuffer_16  = 0x0210;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8017 * 4, SendBuffer_16);
	SendBuffer_32  = 0x11D0E031;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8016 * 4, SendBuffer_32);
	sprintf(send_buffer, "QSFP 2 local MAC:  02:10:11:D0:E0:31\n\r");
    printf("%s", send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));

	SendBuffer_32  = 0xC0A80a64;
	//SendBuffer_32  = 0xC0A86564;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8019 * 4, SendBuffer_32);
	sprintf(send_buffer, "QSFP 2 dest IP:    192.168.10.100\n\r");
    printf("%s", send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));

	SendBuffer_16  = 1001;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x8018 * 4, SendBuffer_16);
	sprintf(send_buffer, "QSFP 2 dest PORT:  1001\n\r");
    printf("%s", send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));

	SendBuffer_32  = 0xC0A80a01;
	hw_write32(XPAR_AXI_LITE2USER_ZMM_0_BASEADDR + 0x801A * 4, SendBuffer_32);
	sprintf(send_buffer, "QSFP 2 gateway IP: 192.168.10.1\n\n\r");
    printf("%s", send_buffer);
	network_send(0, send_buffer, strlen(send_buffer));
    
    // 等待以太网配置完成
	sprintf(send_buffer, "Please Configure Ethernet......\r\n");
	ConfigureDone = 0;
    while(set != 1) {
        cnt++;
        if(cnt == 4000) {
            printf("%s", send_buffer);
            network_send(0, send_buffer, strlen(send_buffer));
            cnt = 0;
        }
        usleep(1000); // 休眠1毫秒
    }
    sprintf(send_buffer, "Ethernet is being Configured......\n");
    printf("Ethernet is being Configured......\n");
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 3. I2C设备初始化 - PCA9535
    // 调用I2C初始化函数
    if (i2c_configure_pca9535() != I2C_SUCCESS) {
        printf("Failed to configure PCA9535\n");
    }

    // 4. GPIO初始化 - 复用已有的led_gpio_init函数
    if (led_gpio_init() != 0) {
        sprintf(send_buffer, "LED GPIO initialization failed!\n");
        printf("LED GPIO initialization failed!\n");
    }
    // 6. 初始化LMK04832 - 使用配置函数
    sleep(1);
	sleep(1);
	sleep(1);
    LMK04832_A_RESET_HIGH();
	LMK04832_A_RESET_LOW();
	LMK04832_A_CS_HIGH();
    
    
    
    
    // 7.先尝试外部时钟配置
    EXT_FLAG=LMK04828_Config_EXT();
	if(EXT_FLAG==0)
	{

		LMK04828_Config_INT();
	}
	else
	{

	}

    // 8. RFdc控制器初始化 
    init_rfdc();
    return 0;
}

// 状态循环函数，读取并显示系统监控数据
void state_loop(char *buffer, size_t buffer_size) {
    u32 TempRawData;                              // 温度原始数据
    u32 VccAuxRawData;                            // PS 辅助电源原始数据
    u32 VccIntRawData;                            // PS 内部电源原始数据
    static u8 set_done_flag = 0;  // 静态变量，保持状态
    double bps;
    float TempData;                               // 温度数据
    float VccAuxData;                             // PS 辅助电源电压
    float VccIntData;                             // PS 内部电源电压
    u64 bps_1 = 0, bps_2 = 0;
    char send_buffer[64];
    // 初始化缓冲区（如果提供）
    if (buffer != NULL && buffer_size > 0) {
        buffer[0] = '\0';
    }
    
    // 更新QSFP28 UDP发送速率
    QSFP28_UDP_TX_bps_update();
    
    // 添加debug打印原始寄存器值
    u32 qsfp1_h = QSFP28_1_UDP_TX_bps_H();
    u32 qsfp1_l = QSFP28_1_UDP_TX_bps_L();
    u32 qsfp2_h = QSFP28_2_UDP_TX_bps_H();
    u32 qsfp2_l = QSFP28_2_UDP_TX_bps_L();
    
    printf("\r\n[DEBUG] QSFP1 H: 0x%08X, L: 0x%08X", qsfp1_h, qsfp1_l);
    printf("\r\n[DEBUG] QSFP2 H: 0x%08X, L: 0x%08X", qsfp2_h, qsfp2_l);
    
    // 获取QSFP1和QSFP2的发送速率，添加有效性检查
    bps_1 = (u64)qsfp1_h << 32;
    bps_1 += qsfp1_l;
    bps_2 = (u64)qsfp2_h << 32;
    bps_2 += qsfp2_l;
    
    printf("\r\n[DEBUG] bps_1: %llu, bps_2: %llu", bps_1, bps_2);
    
    // 打印分隔线
    sprintf(send_buffer, "\r\n===================================");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 显示QSFP1发送速率
    bps = (double)bps_1 / 1024.0 / 1024.0 / 1024.0; // 使用double提高精度
	sprintf(send_buffer, "\r\nQSFP 1 tx rate: %0d.%03d GByte/s.",(int)(bps), SysMonPsuFractionToInt(bps));
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));

	bps = (double)bps_2/1024.0 / 1024.0 / 1024.0;
	sprintf(send_buffer, "\r\nQSFP 2 tx rate: %0d.%03d GByte/s.",(int)(bps), SysMonPsuFractionToInt(bps));
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
        
    // 读取并显示温度
    TempRawData = get_sysmon_temperature();
    TempData = XSysMonPsu_RawToTemperature_OnChip(TempRawData);
    sprintf(send_buffer, "\r\nTemperature   : %0d.%03d Centigrades.",(int)(TempData), SysMonPsuFractionToInt(TempData));
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 读取并显示VCCINT电压
    VccIntRawData = get_sysmon_vccint();
    VccIntData = XSysMonPsu_RawToVoltage(VccIntRawData);
    sprintf(send_buffer, "\r\nVCCINT        : %0d.%03d Volts.",(int)(VccIntData), SysMonPsuFractionToInt(VccIntData));
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    
    // 读取并显示VCCAUX电压，添加有效性检查
    VccAuxRawData = get_sysmon_vccaux();
    VccAuxData = XSysMonPsu_RawToVoltage(VccAuxRawData);
    sprintf(send_buffer, "\r\nVCCAUX        : %0d.%03d Volts.\r\n",(int)(VccAuxData), SysMonPsuFractionToInt(VccAuxData));
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    // 打印结束分隔线
	sprintf(send_buffer, "\r\n===================================");
    printf("%s", send_buffer);
    network_send(0, send_buffer, strlen(send_buffer));
    int cnt = 0;
    // 处理配置完成状态
	while(set != 1)
	{
		cnt++;
		if(cnt == 4000)
		{
            printf("%s", send_buffer);
            network_send(0, send_buffer, strlen(send_buffer));
			cnt=0;
		}
		usleep(1000);
    	ConfigureDone = 0;
		set_done_flag = 1;
	}
	if(set_done_flag)
	{
		set_done_flag = 0;
		usleep(6000000);
		sprintf(send_buffer, "\r\nInitialization completed!\r\n");
        printf("%s", send_buffer);
        network_send(0, send_buffer, strlen(send_buffer));
		ConfigureDone = 1;
	}
}
