#ifndef __MPU6500_H
#define __MPU6500_H

#include "main.h"

/* STM32F1 的 HAL 库要求传入"7位地址左移1位后的8位地址"。
 * MPU6500 的 7 位地址是 0x68,左移 1 位后 = 0xD0。
 * (注意:F4 等新 HAL 直接收 7 位地址,F1 必须自己左移,这是 F1 的坑) */
#define MPU6500_ADDR         0xD0

// 寄存器定义
#define MPU6500_WHO_AM_I     0x75
#define MPU6500_PWR_MGMT_1   0x6B
#define MPU6500_PWR_MGMT_2   0x6C
#define MPU6500_SMPLRT_DIV   0x19
#define MPU6500_CONFIG       0x1A
#define MPU6500_GYRO_CONFIG  0x1B
#define MPU6500_ACCEL_CONFIG 0x1C
#define MPU6500_ACCEL_XOUT_H 0x3B

uint8_t MPU6500_ReadReg(uint8_t reg);
void    MPU6500_WriteReg(uint8_t reg, uint8_t data);
uint8_t MPU6500_GetID(void);
void    MPU6500_Init(void);
void    MPU6500_GetAccel(int16_t *ax, int16_t *ay, int16_t *az);

#endif
