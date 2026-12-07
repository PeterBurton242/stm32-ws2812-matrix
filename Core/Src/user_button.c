/*
 * user_button.c
 *
 *  Created on: Dec 7, 2026
 *      Author: peterburton
 */

#include "main.h"
#include "user_button.h"

static uint8_t button_flag = 0;

void User_Button_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_13)
    {
        button_flag = 1;
    }
}

void Clear_User_Button(void){
	if(button_flag == 1){
		button_flag = 0;
	}
}

uint8_t Get_User_Button_State(void){
	return button_flag;
}
