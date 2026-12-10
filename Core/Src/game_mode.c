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
void Display_Challange_Mode_Box(void);
void Update_Challenege_Pixel(uint16_t shot_num, ShotResult shot_result);
void Display_Challenge_Stats(uint8_t num_makes);

ShotResult Wait_For_Shot_Result(void);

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

ShotResult Wait_For_Shot_Result(void){
	// INIT
	ShotScore turn_score;
	turn_score.attempts = 0;
	turn_score.makes = 0;

	// WAIT for something to happen on the hoop
	while(turn_score.attempts == 0){
		if(Get_User_Button_State()){
			break;
		}
		Score_Tracker_Update(&turn_score);
	}
	uint32_t now = HAL_GetTick();
	uint32_t end_delay_time = now + 800;
	while(now < end_delay_time){
		now = HAL_GetTick();
		Score_Tracker_Update(&turn_score);
	}
	// After delay make sure we have the right result
	return Get_Last_Shot_Result();
}

void Pig_Mode(PigContext *p_ctx){
	// make sure in pig mode
	switch(p_ctx->state){
		case STATE_GAME_START:
			p_ctx->game_complete = 0;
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
			// Get the shot result for the player turn
			ShotResult turn_shot_result = Wait_For_Shot_Result();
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
					if(((p_ctx->player1_letters) >= 3) || ((p_ctx->player2_letters) >= 3)){
						// display loser's letters
						if(p_ctx->current_player == 1){
							Display_Pig_Score(p_ctx->current_player, p_ctx->player1_letters);
							HAL_Delay(2000);
						}
						else{
							Display_Pig_Score(p_ctx->current_player, p_ctx->player2_letters);
							HAL_Delay(2000);
						}
						p_ctx->state = STATE_GAME_OVER;
					}
					p_ctx->pressure = (p_ctx->pressure + 1) % 2;
					p_ctx->current_player = (p_ctx->current_player % 2) + 1;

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
			p_ctx->game_complete = 1;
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
			ctx->game_complete = 0;
			ctx->state = STATE_PLAYER_TURN;
			break;
		case STATE_PLAYER_TURN:
			Score_Tracker_Update(&ctx->shot_score);
			Matrix_Display_Score(ctx->shot_score.makes, ctx->shot_score.attempts);
			break;
		default:
			ctx->state = STATE_GAME_OVER;
			ctx->game_complete = 1;
			break;

	}
		//////////
}

void Display_Challange_Mode_Box(void){
	WS2812_Clear();
	for(uint16_t i = 0; i < 5; i++){
		for(uint16_t j = 0; j < 5; j++){
			uint16_t x = i * 2 + 7;
			uint16_t y = j * 2;
			Matrix_Set_Pixel(x, y, 0, 0, 50);
		}
	}
	HAL_Delay(70);
	WS2812_Show();
}


void Update_Challenege_Pixel(uint16_t shot_num, ShotResult shot_result){
	uint16_t x = ((shot_num % 5) * 2) + 7;
	uint16_t y = (shot_num / 5) * 2;
	if(shot_result == SHOT_MAKE){
		Matrix_Set_Pixel(x, y, 0, 50, 0);
	}
	else{
		Matrix_Set_Pixel(x, y, 50, 0, 0);
	}
	WS2812_Show();
}

void Display_Challenge_Stats(uint8_t num_makes){
	char stats_string[6];
	snprintf(stats_string, sizeof(stats_string), "%d/%d", num_makes, 25);
	WS2812_Clear();
	Matrix_Draw_String(stats_string, 0, 0, 35, 45);
	WS2812_Show();
}

void Challange_Mode(ChallengeContext *c_ctx){
	switch(c_ctx->state){
		case STATE_GAME_START:
			// display the 5 x 5 box in blue
			Display_Challange_Mode_Box();
			//init stuff
			c_ctx->shot_number = 0;
			c_ctx->makes = 0;
			//move into player turn
			c_ctx->state = STATE_PLAYER_TURN;
			break;
		case STATE_PLAYER_TURN:
			ShotResult turn_shot_result = Wait_For_Shot_Result();
			if(turn_shot_result == SHOT_MAKE){
				c_ctx->makes++;
			}
			Update_Challenege_Pixel(c_ctx->shot_number, turn_shot_result);
			// advance to next led
			c_ctx->shot_number++;
			if(c_ctx->shot_number >= 25){
				c_ctx->state = STATE_GAME_OVER;
			}
			break;

		case STATE_GAME_OVER:
			c_ctx->game_complete = 1;
			Matrix_Display_Score(c_ctx->makes, 25);
			HAL_Delay(1000);
			break;

	}
}
