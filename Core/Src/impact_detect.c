#include "impact_detect.h"
#include "lis3dh.h"
#include "main.h"

// Impact interrupt configuration
#define IMPACT_INTERRUPT_PIN       GPIO_PIN_1
#define IMPACT_RETRY_INTERVAL_MS   20U

// Pending accelerometer interrupt
static volatile uint8_t impact_pending = 0;

// I2C error recovery
static uint8_t retry_pending = 0;
static uint32_t last_error_time = 0;


// Atomically read and clear the pending interrupt
static uint8_t Impact_Consume_Pending(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    uint8_t pending = impact_pending;

    impact_pending = 0;

    __set_PRIMASK(primask);

    return pending;
}


// Called by the STM32 GPIO EXTI callback
void Impact_Detect_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin == IMPACT_INTERRUPT_PIN){

        impact_pending = 1;
    }
}


// Initialize the impact detection module
HAL_StatusTypeDef Impact_Detect_Init(void)
{
    impact_pending = 0;

    retry_pending = 0;

    last_error_time = 0;

    // Initialize the accelerometer and propagate errors
    return LIS3DH_Init();
}


// Check for a new impact
ImpactResult Impact_Detection(void)
{
    uint32_t now = HAL_GetTick();

    // Wait before retrying a failed I2C transaction
    if(retry_pending){

        if((now - last_error_time) <
           IMPACT_RETRY_INTERVAL_MS){

            return IMPACT_UNDEF;
        }
    }

    // Check and consume the pending interrupt
    if(!Impact_Consume_Pending()){

        return IMPACT_NO;
    }

    // Read and acknowledge the sensor interrupt
    uint8_t impact = 0;

    HAL_StatusTypeDef status =
        LIS3DH_ReadImpact(&impact);

    // Recover from a failed I2C transaction
    if(status != HAL_OK){

        // Retry acknowledgment because the sensor
        // interrupt may still be latched
        impact_pending = 1;

        retry_pending = 1;

        last_error_time = HAL_GetTick();

        return IMPACT_UNDEF;
    }

    // Successful communication
    retry_pending = 0;

    // Return the validated impact result
    if(impact){

        return IMPACT_YES;
    }

    return IMPACT_NO;
}
