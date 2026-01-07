#ifndef SYSMON_H
#define SYSMON_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// 不包含unistd.h，避免与main.c中的自定义函数冲突
// 不包含fcntl.h，使用main.c中已定义的函数

// 定义IIO设备路径
#define IIO_DEVICE_PATH "/sys/bus/iio/devices/iio:device0"

// 温度传感器通道映射
#define XSM_TEMP_CHANNEL 7    // PS温度传感器通道
#define XSM_PL_TEMP_CHANNEL 8 // PL温度传感器通道

// 电压通道映射
#define XSM_VCCINT_CHANNEL 0  // VCCINT电压通道
#define XSM_VCCAUX_CHANNEL 1  // VCCAUX电压通道

// 温度电压通道定义
#define XSM_CH_TEMP     0x00  // 温度通道
#define XSM_CH_SUPPLY1  0x01  // VCCINT通道
#define XSM_CH_SUPPLY3  0x03  // VCCAUX通道
#define XSYSMON_PS      0x00  // PS模块标识

// 转换宏定义（与Xilinx XSysMonPsu兼容）
#define XSysMonPsu_RawToTemperature_OnChip(AdcData) (((float)(AdcData)/65536.0f)/0.00196342531f ) - 280.2309f
#define XSysMonPsu_RawToVoltage(AdcData) ((((float)(AdcData)) * (3.0f))/65536.0f)

// 内部函数声明
int read_int_from_file(const char *file_path, int *value);
int read_float_from_file(const char *file_path, float *value);
int read_file_as_int(const char* file_path);
float get_temperature_from_iio(int channel);
float get_voltage_from_iio(int channel);

// 函数声明
int ps_sysmon_init(void);
uint16_t XSysMonPsu_GetAdcData(uint8_t Channel, uint32_t Block);

// 获取温度电压数据的函数
uint16_t get_sysmon_temperature(void);
uint16_t get_sysmon_vccint(void);
uint16_t get_sysmon_vccaux(void);

// QSFP28相关功能已移除，直接在init_47DR_PLL.c中实现

#endif // SYSMON_H