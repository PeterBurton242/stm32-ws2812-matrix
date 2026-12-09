/*
 * game_mode.c
 *
 *  Created on: Dec 7, 2026
 *      Author: peterburton
 */

#include "game_mode.h"
#include "user_button.h"
#include "matrix.h"
#include <stdio.h>
#include "ws2812.h"

void Get_Pig_Score(char *pig_string, uint8_t num_letters);
void Display_Pig_Score(uint8_t player, uint8_t num_letters);

void Display_Pig_Score(uint8_t player, uint8_t num_letters){
	char player_string[2];
	char letters_string[4];
	snprintf(player_string, sizeof(player_string), "%d", player);
	Get_Pig_Score(letters_string, num_letters);
	WS2812_Clear();
	Matrix_Draw_String(player_string, 0, 0, 50, 0);
	Matrix_Draw_String(letters_string, 5, 50, 25, 30);
	WS2812_Show();
}

void Get_Pig_Score(char *pig_string, uint8_t num_letters){

	switch(num_letters){
		case 0:
			snprintf(pig_string, 4, "---");
			break;
		case 1:
			snprintf(pig_string, 4, "P--");
			break;
		case 2:
			snprintf(pig_string, 4, "PI-");
			break;
		case 3:
			snprintf(pig_string, 4, "PIG");
			break;
		default:
			snprintf(pig_string, 4, "ERR");
			break;
	}
}

void Pig_Mode(PigContext *p_ctx){
	// make sure in pig mode
	switch(p_ctx->state){
		case STATE_GAME_START:
			p_ctx->current_player = 1;
			p_ctx->player1_letters = 0;
			p_ctx->player2_letters = 0;
			p_ctx->pressure = 0;
			p_ctx->state = STATE_PLAYER_TURN;
			Matrix_Write_String("GAME START", 0, 0, 50);
			break;

		case STATE_PLAYER_TURN:
			// display players letters
			if(p_ctx->current_player == 1){
				Display_Pig_Score(p_ctx->current_player, p_ctx->player1_letters);
			}
			else{
				Display_Pig_Score(p_ctx->current_player, p_ctx->player2_letters);
			}
			// INIT
			p_ctx->turn_score.attempts = 0;
			p_ctx->turn_score.makes = 0;

			// WAIT for something to happen on the hoop
			while(p_ctx->turn_score.attempts == 0){
				if(Get_User_Button_State()){
					break;
				}
				Score_Tracker_Update(&p_ctx->turn_score);
			}
			uint32_t now = HAL_GetTick();
			uint32_t end_delay_time = now + 800;
			while(now < end_delay_time){
				now = HAL_GetTick();
				Score_Tracker_Update(&p_ctx->turn_score);
			}
			// After delay make sure we have the right result
			ShotResult turn_shot_result = Get_Last_Shot_Result();
			// next turn/state logic
			if(turn_shot_result == SHOT_MAKE){
				p_ctx->pressure = (p_ctx->pressure + 1) % 2;
				p_ctx->current_player = (p_ctx->current_player % 2) + 1;
			}
			else{
				if(p_ctx->pressure == 1){
					if(p_ctx->current_player == 1) /*player 1*/{
						p_ctx->player1_letters++;
					}
					else{
						p_ctx->player2_letters++;
					}
					p_ctx->pressure = (p_ctx->pressure + 1) % 2;
					p_ctx->current_player = (p_ctx->current_player % 2) + 1;
					if(((p_ctx->player1_letters) >= 3) || ((p_ctx->player2_letters) >= 3)){
						p_ctx->state = STATE_GAME_OVER;
						break;
					}

				}
				else{
					p_ctx->current_player = (p_ctx->current_player % 2) + 1;
				}
			}
			break;
		case STATE_GAME_OVER:
			Matrix_Write_String("GAME OVER", 50, 0, 0);
			if(p_ctx->current_player == 1){
				Matrix_Write_String("PLAYER 1 WINS", 0, 50, 0);
			}
			else{
				Matrix_Write_String("PLAYER 2 WINS", 0, 50, 0);
			}
			p_ctx->state = STATE_GAME_START; // move back to menu
			break;

	}
}

void Shoot_Around_Mode(GameContext *ctx){
	switch(ctx->state){
		case STATE_GAME_START:
			// display somthing at the start of the game
			// move into player turn
			ctx->shot_score.attempts = 0;
			ctx->shot_score.makes = 0;
			ctx->state = STATE_PLAYER_TURN;
			break;
		case STATE_PLAYER_TURN:
			Score_Tracker_Update(&ctx->shot_score);
			Matrix_Display_Score(ctx->shot_score.makes, ctx->shot_score.attempts);
			break;
		default:
			ctx->mode = MODE_MENU;
			break;

	}
		//////////
}
