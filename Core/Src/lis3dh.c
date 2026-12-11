#include "lis3dh.h"
#include "i2c.h"

#include <stddef.h>

// I2C configuration
#define LIS3DH_I2C_TIMEOUT_MS           10U
#define LIS3DH_AUTO_INCREMENT           0x80U

// Accelerometer configuration
#define LIS3DH_ODR_400HZ_XYZ            0x77U
#define LIS3DH_BDU_16G_HIGH_RES         0xB8U
#define LIS3DH_SENSITIVITY_G_PER_LSB    0.012f

// Interrupt configuration
#define LIS3DH_INT1_DISABLED           0x00U
#define LIS3DH_INT1_ENABLED            0x40U
#define LIS3DH_HIGH_PASS_INT1           0x01U
#define LIS3DH_IMPACT_AXIS_CONFIG       0x2AU
#define LIS3DH_IMPACT_THRESHOLD         0x02U
#define LIS3DH_IMPACT_DURATION          0x00U
#define LIS3DH_LATCH_INT1               0x08U
#define LIS3DH_INT_ACTIVE_LOW           0x02U


// Write one accelerometer register
HAL_StatusTypeDef LIS3DH_WriteRegister(uint8_t reg,
                                      uint8_t value)
{
    return HAL_I2C_Mem_Write(
        &hi2c1,
        LIS3DH_ADDR,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        &value,
        1,
        LIS3DH_I2C_TIMEOUT_MS
    );
}


// Read one accelerometer register
HAL_StatusTypeDef LIS3DH_ReadRegister(uint8_t reg,
                                     uint8_t *value)
{
    if(value == NULL){
        return HAL_ERROR;
    }

    return HAL_I2C_Mem_Read(
        &hi2c1,
        LIS3DH_ADDR,
        reg,
        I2C_MEMADD_SIZE_8BIT,
        value,
        1,
        LIS3DH_I2C_TIMEOUT_MS
    );
}


// Read the sensor identification register
HAL_StatusTypeDef LIS3DH_ReadID(uint8_t *id)
{
    return LIS3DH_ReadRegister(
        LIS3DH_WHO_AM_I,
        id
    );
}


// Configure the impact threshold
HAL_StatusTypeDef LIS3DH_SetImpactThreshold(uint8_t threshold)
{
    // Threshold register is seven bits wide
    if(threshold > 0x7FU){
        return HAL_ERROR;
    }

    return LIS3DH_WriteRegister(
        LIS3DH_INT1_THS,
        threshold
    );
}


// Configure the accelerometer's impact interrupt
static HAL_StatusTypeDef LIS3DH_EnableImpactInterrupt(void)
{
    HAL_StatusTypeDef status;

    uint8_t ctrl5;
    uint8_t ctrl6;
    uint8_t reference;
    uint8_t int_source;

    // Disable interrupt output during configuration
    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG3,
        LIS3DH_INT1_DISABLED
    );

    if(status != HAL_OK){
        return status;
    }

    // Enable high-pass filtering for interrupt generator 1
    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG2,
        LIS3DH_HIGH_PASS_INT1
    );

    if(status != HAL_OK){
        return status;
    }

    // Reset the high-pass filter reference
    status = LIS3DH_ReadRegister(
        LIS3DH_REFERENCE,
        &reference
    );

    if(status != HAL_OK){
        return status;
    }

    // Configure OR combination of X, Y and Z high events
    status = LIS3DH_WriteRegister(
        LIS3DH_INT1_CFG,
        LIS3DH_IMPACT_AXIS_CONFIG
    );

    if(status != HAL_OK){
        return status;
    }

    // Configure impact threshold
    status = LIS3DH_SetImpactThreshold(
        LIS3DH_IMPACT_THRESHOLD
    );

    if(status != HAL_OK){
        return status;
    }

    // No additional interrupt duration requirement
    status = LIS3DH_WriteRegister(
        LIS3DH_INT1_DURATION,
        LIS3DH_IMPACT_DURATION
    );

    if(status != HAL_OK){
        return status;
    }

    // Read CTRL_REG5
    status = LIS3DH_ReadRegister(
        LIS3DH_CTRL_REG5,
        &ctrl5
    );

    if(status != HAL_OK){
        return status;
    }

    // Enable latched interrupt mode
    ctrl5 |= LIS3DH_LATCH_INT1;

    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG5,
        ctrl5
    );

    if(status != HAL_OK){
        return status;
    }

    // Configure active-high interrupt polarity
    status = LIS3DH_ReadRegister(
        LIS3DH_CTRL_REG6,
        &ctrl6
    );

    if(status != HAL_OK){
        return status;
    }

    ctrl6 &= (uint8_t)~LIS3DH_INT_ACTIVE_LOW;

    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG6,
        ctrl6
    );

    if(status != HAL_OK){
        return status;
    }

    // Clear any latched interrupt before enabling output
    status = LIS3DH_ReadRegister(
        LIS3DH_INT1_SRC,
        &int_source
    );

    if(status != HAL_OK){
        return status;
    }

    // Route interrupt generator 1 to the INT1 pin
    return LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG3,
        LIS3DH_INT1_ENABLED
    );
}


// Initialize the accelerometer
HAL_StatusTypeDef LIS3DH_Init(void)
{
    HAL_StatusTypeDef status;

    uint8_t id;

    // Verify sensor identity
    status = LIS3DH_ReadID(&id);

    if(status != HAL_OK){
        return status;
    }

    if(id != LIS3DH_EXPECTED_ID){
        return HAL_ERROR;
    }

    // Disable interrupt routing before configuration
    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG3,
        LIS3DH_INT1_DISABLED
    );

    if(status != HAL_OK){
        return status;
    }

    // Configure full-scale range and resolution
    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG4,
        LIS3DH_BDU_16G_HIGH_RES
    );

    if(status != HAL_OK){
        return status;
    }

    // Enable accelerometer at 400 Hz
    status = LIS3DH_WriteRegister(
        LIS3DH_CTRL_REG1,
        LIS3DH_ODR_400HZ_XYZ
    );

    if(status != HAL_OK){
        return status;
    }

    // Allow initial acceleration samples to settle
    HAL_Delay(20);

    // Configure the impact interrupt
    return LIS3DH_EnableImpactInterrupt();
}


// Read acceleration in units of g
HAL_StatusTypeDef LIS3DH_ReadAcceleration(float *x,
                                         float *y,
                                         float *z)
{
    if(x == NULL || y == NULL || z == NULL){
        return HAL_ERROR;
    }

    uint8_t data[6];

    // Read all three axes in one I2C transaction
    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        LIS3DH_ADDR,
        LIS3DH_OUT_X_L | LIS3DH_AUTO_INCREMENT,
        I2C_MEMADD_SIZE_8BIT,
        data,
        sizeof(data),
        LIS3DH_I2C_TIMEOUT_MS
    );

    if(status != HAL_OK){
        return status;
    }

    // Combine low and high register bytes
    int16_t raw_x = (int16_t)(
        ((uint16_t)data[1] << 8) | data[0]
    );

    int16_t raw_y = (int16_t)(
        ((uint16_t)data[3] << 8) | data[2]
    );

    int16_t raw_z = (int16_t)(
        ((uint16_t)data[5] << 8) | data[4]
    );

    // Convert left-aligned 12-bit values
    raw_x /= 16;
    raw_y /= 16;
    raw_z /= 16;

    // Convert raw acceleration to g
    *x = raw_x * LIS3DH_SENSITIVITY_G_PER_LSB;
    *y = raw_y * LIS3DH_SENSITIVITY_G_PER_LSB;
    *z = raw_z * LIS3DH_SENSITIVITY_G_PER_LSB;

    return HAL_OK;
}


// Check whether new acceleration data is available
HAL_StatusTypeDef LIS3DH_DataReady(uint8_t *ready)
{
    if(ready == NULL){
        return HAL_ERROR;
    }

    *ready = 0;

    uint8_t status_reg;

    HAL_StatusTypeDef status = LIS3DH_ReadRegister(
        LIS3DH_STATUS_REG,
        &status_reg
    );

    if(status != HAL_OK){
        return status;
    }

    *ready = (status_reg & LIS3DH_ZYXDA) != 0;

    return HAL_OK;
}


// Read and acknowledge a latched impact interrupt
HAL_StatusTypeDef LIS3DH_ReadImpact(uint8_t *impact)
{
    if(impact == NULL){
        return HAL_ERROR;
    }

    *impact = 0;

    uint8_t source;

    HAL_StatusTypeDef status = LIS3DH_ReadRegister(
        LIS3DH_INT1_SRC,
        &source
    );

    if(status != HAL_OK){
        return status;
    }

    // Verify that an interrupt was actually generated
    *impact = (source & LIS3DH_INT1_IA) != 0;

    return HAL_OK;
}
