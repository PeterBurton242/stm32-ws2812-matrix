/*
 * user_button.c
 *
 *  Created on: Dec 7, 2026
 *      Author: peterburton
 */

#include "main.h"
#include "user_button.h"

// Button configuration
#define USER_BUTTON_PIN       GPIO_PIN_13
#define BUTTON_DEBOUNCE_MS    50U

// Pending button event
static volatile uint8_t button_flag = 0;

// Debounce variables
static uint32_t last_press_time = 0;
static uint8_t first_press = 1;

// Called by the STM32 GPIO EXTI callback
void User_Button_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin != USER_BUTTON_PIN){
        return;
    }

    uint32_t now = HAL_GetTick();

    // Accept the press if the debounce interval has elapsed
    if(first_press ||
       (now - last_press_time) >= BUTTON_DEBOUNCE_MS){

        button_flag = 1;

        last_press_time = now;

        first_press = 0;
    }
}

// Clear any pending button event
void Clear_User_Button(void)
{
    button_flag = 0;
}

// Check whether a button event is pending
uint8_t Get_User_Button_State(void)
{
    return button_flag;
}

// Read and clear a pending button event atomically
uint8_t Consume_User_Button(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    uint8_t pressed = button_flag;

    button_flag = 0;

    __set_PRIMASK(primask);

    return pressed;
}
