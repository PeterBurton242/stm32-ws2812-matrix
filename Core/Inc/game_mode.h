/*
 * game_mode.h
 *
 *  Created on: Dec 7, 2026
 *      Author: peterburton
 */

#ifndef GAME_MODE_H
#define GAME_MODE_H

#include "shot_classification.h"

typedef enum{
	MODE_MENU,
	MODE_SHOOT_AROUND,
	MODE_PIG,
	MODE_CHALLENGE
} GameMode;

typedef enum{
	STATE_GAME_START,
	STATE_PLAYER_TURN,
	STATE_GAME_OVER
} GameState;

typedef struct{
	uint8_t game_complete;
	GameState state;
	uint8_t current_player;
	ShotScore shot_score;
} GameContext;

typedef struct{
	uint8_t game_complete;
	GameState state;
	uint8_t shot_number;
	uint8_t makes;
	ShotScore turn_score;
} ChallengeContext;

typedef struct{
	uint8_t game_complete;
	GameState state;
	uint8_t current_player;
	uint8_t player1_letters;
	uint8_t player2_letters;
	uint8_t pressure;
	ShotScore turn_score;
} PigContext;

void Shoot_Around_Mode(GameContext *ctx);
void Pig_Mode(PigContext *p_ctx);
void Challange_Mode(ChallengeContext *c_ctx);
//void shoot_around_mode(GameContext *ctx);

#endif /* GAME_MODE_H */
