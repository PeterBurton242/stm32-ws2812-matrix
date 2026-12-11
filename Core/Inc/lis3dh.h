#ifndef LIS3DH_H
#define LIS3DH_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

// I2C device address
#define LIS3DH_ADDR_7BIT       0x19U
#define LIS3DH_ADDR            (LIS3DH_ADDR_7BIT << 1)

// Identification
#define LIS3DH_WHO_AM_I        0x0FU
#define LIS3DH_EXPECTED_ID     0x33U

// Control registers
#define LIS3DH_CTRL_REG1       0x20U
#define LIS3DH_CTRL_REG2       0x21U
#define LIS3DH_CTRL_REG3       0x22U
#define LIS3DH_CTRL_REG4       0x23U
#define LIS3DH_CTRL_REG5       0x24U
#define LIS3DH_CTRL_REG6       0x25U

// Reference and status registers
#define LIS3DH_REFERENCE       0x26U
#define LIS3DH_STATUS_REG      0x27U

// Acceleration output registers
#define LIS3DH_OUT_X_L        0x28U
#define LIS3DH_OUT_X_H        0x29U
#define LIS3DH_OUT_Y_L        0x2AU
#define LIS3DH_OUT_Y_H        0x2BU
#define LIS3DH_OUT_Z_L        0x2CU
#define LIS3DH_OUT_Z_H        0x2DU

// Interrupt registers
#define LIS3DH_INT1_CFG       0x30U
#define LIS3DH_INT1_SRC       0x31U
#define LIS3DH_INT1_THS       0x32U
#define LIS3DH_INT1_DURATION  0x33U

// Register bit masks
#define LIS3DH_ZYXDA          0x08U
#define LIS3DH_INT1_IA        0x40U

// Initialization
HAL_StatusTypeDef LIS3DH_Init(void);

// Register communication
HAL_StatusTypeDef LIS3DH_WriteRegister(uint8_t reg,
                                      uint8_t value);

HAL_StatusTypeDef LIS3DH_ReadRegister(uint8_t reg,
                                     uint8_t *value);

HAL_StatusTypeDef LIS3DH_ReadID(uint8_t *id);

// Acceleration measurements
HAL_StatusTypeDef LIS3DH_ReadAcceleration(float *x,
                                         float *y,
                                         float *z);

HAL_StatusTypeDef LIS3DH_DataReady(uint8_t *ready);

// Impact detection
HAL_StatusTypeDef LIS3DH_SetImpactThreshold(uint8_t threshold);

HAL_StatusTypeDef LIS3DH_ReadImpact(uint8_t *impact);

#endif
