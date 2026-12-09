#include "mpu6500.h"
#include "i2c.h"

extern I2C_HandleTypeDef hi2c2;   // CubeMX 生成的 I2C2 句柄

// 读一个寄存器
uint8_t MPU6500_ReadReg(uint8_t reg)
{
    uint8_t data = 0;
    HAL_I2C_Mem_Read(&hi2c2, MPU6500_ADDR, reg,
                     I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    return data;
}

// 写一个寄存器
void MPU6500_WriteReg(uint8_t reg, uint8_t data)
{
    HAL_I2C_Mem_Write(&hi2c2, MPU6500_ADDR, reg,
                      I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
}

// 读 WHO_AM_I,验证通信是否正常 (MPU6500 应返回 0x70)
uint8_t MPU6500_GetID(void)
{
    return MPU6500_ReadReg(MPU6500_WHO_AM_I);
}

// 初始化
void MPU6500_Init(void)
{
    MPU6500_WriteReg(MPU6500_PWR_MGMT_1, 0x01);    // 唤醒
    MPU6500_WriteReg(MPU6500_PWR_MGMT_2, 0x00);
    MPU6500_WriteReg(MPU6500_SMPLRT_DIV, 0x04);
    MPU6500_WriteReg(MPU6500_CONFIG, 0x06);
    MPU6500_WriteReg(MPU6500_GYRO_CONFIG, 0x18);    // ±2000°/s
    MPU6500_WriteReg(MPU6500_ACCEL_CONFIG, 0x18);   // ±16g
}

// 读加速度(6个寄存器连续读)
void MPU6500_GetAccel(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];
    HAL_I2C_Mem_Read(&hi2c2, MPU6500_ADDR, MPU6500_ACCEL_XOUT_H,
                     I2C_MEMADD_SIZE_8BIT, buf, 6, 100);
    *ax = (int16_t)((buf[0] << 8) | buf[1]);
    *ay = (int16_t)((buf[2] << 8) | buf[3]);
    *az = (int16_t)((buf[4] << 8) | buf[5]);
}
