/*
 * game_manager.c
 *
 *  Created on: Dec 9, 2026
 *      Author: peterburton
 */


#include "game_manager.h"
#include "game_mode.h"
#include "user_button.h"
#include "main.h"
#include "matrix.h"


void Diplay_Selected_Mode(GameMode selected_game);
void Next_Game_Mode(GameMode* current_selected_game);

void Manager_Init(ManagerContext* m_ctx){
	m_ctx->game_context_created = 0;
	m_ctx->mode = MODE_MENU;
	m_ctx->selected_game = MODE_SHOOT_AROUND;
	m_ctx->timer_start = 0;
	m_ctx->timer_set = 0;
}
//// game_loop
/// check the button --> if its pressed go into menu mode
/// otherwise continue the game_mode that is selcted
/// menu

void Manager_Update(ManagerContext* m_ctx){
	uint32_t now = HAL_GetTick();
	if(m_ctx->mode != MODE_MENU){
		m_ctx->timer_set = 0;
		if(Get_User_Button_State()){
			m_ctx->mode = MODE_MENU;
			Clear_User_Button();
		}
	}
	switch(m_ctx->mode){
		case(MODE_MENU):
			Diplay_Selected_Mode(m_ctx->selected_game);
			if(!m_ctx->timer_set){
				m_ctx->timer_start = now;
				m_ctx->timer_set = 1;
			}
			m_ctx->game_context_created = 0;
			if(Get_User_Button_State()){
				//// move to next game mode
				Next_Game_Mode(&m_ctx->selected_game);
				Clear_User_Button();
				m_ctx->timer_start = now;
				m_ctx->timer_set = 0;
			}
			else if((now - m_ctx->timer_start) > 4000){
				m_ctx->mode = m_ctx->selected_game;
			}
			break;
		case(MODE_PIG):
			if(!m_ctx->game_context_created){
				m_ctx->pig_context.state = STATE_GAME_START;
				m_ctx->game_context_created = 1;
			}
			Pig_Mode(&m_ctx->pig_context);
			break;
		case(MODE_SHOOT_AROUND):
			if(!m_ctx->game_context_created){
				m_ctx->shoot_around_context.state = STATE_GAME_START;
				m_ctx->game_context_created = 1;
			}
			Shoot_Around_Mode(&m_ctx->shoot_around_context);
			break;
	}


}

void Next_Game_Mode(GameMode* current_selected_game){
	switch(*current_selected_game){
		case(MODE_SHOOT_AROUND):
			*current_selected_game = MODE_PIG;
			break;
		case(MODE_PIG):
			*current_selected_game = MODE_SHOOT_AROUND;
			break;
		default:
			*current_selected_game = MODE_SHOOT_AROUND;
			break;
		/// ...
	}
}


void Diplay_Selected_Mode(GameMode selected_game){
	switch(selected_game){
		case(MODE_SHOOT_AROUND):
			Matrix_Write_String("SHOOT AROUND", 0, 0, 50);
			break;
		case(MODE_PIG):
			Matrix_Write_String("PIG", 50, 25, 30);
			break;
		default:
			Matrix_Write_String("ERROR NOT A SUPPORTED MODE", 0, 0, 50);
			break;
		/// ...
	}
}

