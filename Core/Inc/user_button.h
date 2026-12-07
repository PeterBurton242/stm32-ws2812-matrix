/*
 * user_button.h
 *
 *  Created on: Dec 7, 2026
 *      Author: peterburton
 */

#ifndef USER_BUTTON_H
#define USER_BUTTON_H

void User_Button_EXTI_Callback(uint16_t GPIO_Pin);
void Clear_User_Button(void);
uint8_t Get_User_Button_State(void);

#endif /* INC_USER_BUTTON_H_ */
