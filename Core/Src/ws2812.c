#include "ws2812.h"
#include "tim.h"
#include <string.h>

// PWM configuration
#define PWM_0               30U
#define PWM_1               60U

#define BITS_PER_LED        24U
#define BYTES_PER_LED       3U
#define RESET_SLOTS         300U

#define PWM_DATA_SIZE       (LED_COUNT * BITS_PER_LED)
#define PWM_BUFFER_SIZE     (PWM_DATA_SIZE + RESET_SLOTS)

#define DMA_TIMEOUT_MS      20U

// LED drawing and transmission buffers
static uint8_t pixel_buffer[LED_COUNT][BYTES_PER_LED];

static uint16_t pwm_buffer[PWM_BUFFER_SIZE];

// DMA state
static volatile uint8_t dma_busy = 0;
static volatile uint8_t dma_complete = 0;
static volatile uint8_t dma_error = 0;

// Display update state
static uint8_t frame_pending = 0;
static uint32_t dma_start_time = 0;


// Convert LED colors into PWM duty cycles
static void WS2812_Encode_Buffer(void)
{
    uint32_t buffer_index = 0;

    for(uint16_t led = 0; led < LED_COUNT; led++){

        for(uint8_t byte = 0; byte < BYTES_PER_LED; byte++){

            uint8_t color = pixel_buffer[led][byte];

            for(int8_t bit = 7; bit >= 0; bit--){

                if(color & (1U << bit)){

                    pwm_buffer[buffer_index++] = PWM_1;
                }
                else{

                    pwm_buffer[buffer_index++] = PWM_0;
                }
            }
        }
    }

    // Generate reset/latch interval
    for(uint16_t i = 0; i < RESET_SLOTS; i++){

        pwm_buffer[buffer_index++] = 0;
    }
}


// Set the color of an individual LED
void WS2812_SetPixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b)
{
    if(index >= LED_COUNT){
        return;
    }

    // WS2812 transmission order is GRB
    pixel_buffer[index][0] = g;
    pixel_buffer[index][1] = r;
    pixel_buffer[index][2] = b;
}


// Clear all LEDs in the drawing buffer
void WS2812_Clear(void)
{
    memset(pixel_buffer, 0, sizeof(pixel_buffer));
}


// Request a display transmission
void WS2812_Show(void)
{
    frame_pending = 1;
}


// Manage non-blocking DMA transmissions
void WS2812_Update(void)
{
    uint32_t now = HAL_GetTick();

    if(dma_busy){

        // Check for DMA failure or timeout
        if(dma_error || (now - dma_start_time) >= DMA_TIMEOUT_MS){

            HAL_TIM_PWM_Stop_DMA(&htim1, TIM_CHANNEL_1);

            dma_busy = 0;
            dma_complete = 0;
            dma_error = 0;

            return;
        }

        // Finish completed transmission
        if(dma_complete){

            HAL_TIM_PWM_Stop_DMA(&htim1, TIM_CHANNEL_1);

            dma_complete = 0;
            dma_busy = 0;
        }
        else{

            return;
        }
    }

    // Check whether a new display frame is ready
    if(!frame_pending){
        return;
    }

    // Convert drawing buffer into PWM data
    WS2812_Encode_Buffer();

    dma_complete = 0;
    dma_error = 0;
    dma_busy = 1;

    frame_pending = 0;
    dma_start_time = HAL_GetTick();

    // Start PWM transmission using DMA
    HAL_StatusTypeDef status = HAL_TIM_PWM_Start_DMA(
        &htim1,
        TIM_CHANNEL_1,
        (uint32_t *)pwm_buffer,
        PWM_BUFFER_SIZE
    );

    // Recover if DMA fails to start
    if(status != HAL_OK){

        HAL_TIM_PWM_Stop_DMA(&htim1, TIM_CHANNEL_1);

        dma_busy = 0;
        dma_complete = 0;
        dma_error = 0;
    }
}


// Check whether a transmission is active or pending
uint8_t WS2812_Is_Busy(void)
{
    return dma_busy || frame_pending;
}


// Called when PWM DMA transmission completes
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM1 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){

        dma_complete = 1;
    }
}


// Called when a timer DMA error occurs
void HAL_TIM_ErrorCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM1){

        dma_error = 1;
    }
}
