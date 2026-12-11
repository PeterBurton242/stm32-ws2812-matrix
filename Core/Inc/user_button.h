#ifndef USER_BUTTON_H_
#define USER_BUTTON_H_

#include <stdint.h>

void User_Button_EXTI_Callback(uint16_t GPIO_Pin);

void Clear_User_Button(void);

uint8_t Get_User_Button_State(void);

uint8_t Consume_User_Button(void);

#endif
