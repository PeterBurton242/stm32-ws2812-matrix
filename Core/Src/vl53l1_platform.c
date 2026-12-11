/**
 *
 * Copyright (c) 2023 STMicroelectronics.
 *
 * All rights reserved.
 *
 * This software is licensed under terms that can be
 * found in the LICENSE file in the root directory
 * of this software component.
 *
 * If no LICENSE file comes with this software,
 * it is provided AS-IS.
 *
 */

#include "vl53l1_platform.h"
#include "i2c.h"

#include <stdint.h>
#include <stddef.h>

// I2C configuration
#define VL53L1_I2C_TIMEOUT_MS    10U

// Platform return codes
#define PLATFORM_OK              0
#define PLATFORM_ERROR          -1
#define PLATFORM_BUSY           -2
#define PLATFORM_TIMEOUT        -3


// Convert STM32 HAL status to a platform return code
static int8_t VL53L1_Convert_Status(
    HAL_StatusTypeDef status)
{
    switch(status){

        case HAL_OK:
            return PLATFORM_OK;

        case HAL_BUSY:
            return PLATFORM_BUSY;

        case HAL_TIMEOUT:
            return PLATFORM_TIMEOUT;

        case HAL_ERROR:
        default:
            return PLATFORM_ERROR;
    }
}


// Write multiple bytes to the sensor
int8_t VL53L1_WriteMulti(uint16_t dev,
                        uint16_t index,
                        uint8_t *pdata,
                        uint32_t count)
{
    // Validate the buffer and transfer size
    if(pdata == NULL ||
       count == 0 ||
       count > UINT16_MAX){

        return PLATFORM_ERROR;
    }

    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(
        &hi2c1,
        dev,
        index,
        I2C_MEMADD_SIZE_16BIT,
        pdata,
        (uint16_t)count,
        VL53L1_I2C_TIMEOUT_MS
    );

    return VL53L1_Convert_Status(status);
}


// Read multiple bytes from the sensor
int8_t VL53L1_ReadMulti(uint16_t dev,
                       uint16_t index,
                       uint8_t *pdata,
                       uint32_t count)
{
    // Validate the buffer and transfer size
    if(pdata == NULL ||
       count == 0 ||
       count > UINT16_MAX){

        return PLATFORM_ERROR;
    }

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(
        &hi2c1,
        dev,
        index,
        I2C_MEMADD_SIZE_16BIT,
        pdata,
        (uint16_t)count,
        VL53L1_I2C_TIMEOUT_MS
    );

    return VL53L1_Convert_Status(status);
}


// Write an 8-bit register value
int8_t VL53L1_WrByte(uint16_t dev,
                    uint16_t index,
                    uint8_t data)
{
    return VL53L1_WriteMulti(
        dev,
        index,
        &data,
        1
    );
}


// Write a 16-bit register value
int8_t VL53L1_WrWord(uint16_t dev,
                    uint16_t index,
                    uint16_t data)
{
    uint8_t buffer[2];

    // Transmit most significant byte first
    buffer[0] = (uint8_t)(data >> 8);
    buffer[1] = (uint8_t)data;

    return VL53L1_WriteMulti(
        dev,
        index,
        buffer,
        sizeof(buffer)
    );
}


// Write a 32-bit register value
int8_t VL53L1_WrDWord(uint16_t dev,
                     uint16_t index,
                     uint32_t data)
{
    uint8_t buffer[4];

    // Transmit most significant byte first
    buffer[0] = (uint8_t)(data >> 24);
    buffer[1] = (uint8_t)(data >> 16);
    buffer[2] = (uint8_t)(data >> 8);
    buffer[3] = (uint8_t)data;

    return VL53L1_WriteMulti(
        dev,
        index,
        buffer,
        sizeof(buffer)
    );
}


// Read an 8-bit register value
int8_t VL53L1_RdByte(uint16_t dev,
                    uint16_t index,
                    uint8_t *data)
{
    if(data == NULL){
        return PLATFORM_ERROR;
    }

    uint8_t value;

    int8_t status = VL53L1_ReadMulti(
        dev,
        index,
        &value,
        sizeof(value)
    );

    if(status != PLATFORM_OK){
        return status;
    }

    *data = value;

    return PLATFORM_OK;
}


// Read a 16-bit register value
int8_t VL53L1_RdWord(uint16_t dev,
                    uint16_t index,
                    uint16_t *data)
{
    if(data == NULL){
        return PLATFORM_ERROR;
    }

    uint8_t buffer[2];

    int8_t status = VL53L1_ReadMulti(
        dev,
        index,
        buffer,
        sizeof(buffer)
    );

    if(status != PLATFORM_OK){
        return status;
    }

    // Combine received bytes into a 16-bit value
    *data = ((uint16_t)buffer[0] << 8) |
             (uint16_t)buffer[1];

    return PLATFORM_OK;
}


// Read a 32-bit register value
int8_t VL53L1_RdDWord(uint16_t dev,
                     uint16_t index,
                     uint32_t *data)
{
    if(data == NULL){
        return PLATFORM_ERROR;
    }

    uint8_t buffer[4];

    int8_t status = VL53L1_ReadMulti(
        dev,
        index,
        buffer,
        sizeof(buffer)
    );

    if(status != PLATFORM_OK){
        return status;
    }

    // Combine received bytes into a 32-bit value
    *data = ((uint32_t)buffer[0] << 24) |
            ((uint32_t)buffer[1] << 16) |
            ((uint32_t)buffer[2] << 8)  |
             (uint32_t)buffer[3];

    return PLATFORM_OK;
}


// Blocking delay used by sensor initialization
// and calibration functions
int8_t VL53L1_WaitMs(uint16_t dev,
                    int32_t wait_ms)
{
    // Device address is not needed for a delay
    (void)dev;

    if(wait_ms < 0){
        return PLATFORM_ERROR;
    }

    if(wait_ms > 0){

        HAL_Delay((uint32_t)wait_ms);
    }

    return PLATFORM_OK;
}
