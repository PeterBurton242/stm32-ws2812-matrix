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
	MODE_NONE,
	MODE_SHOOT_AROUND,
	MODE_PIG,
	MODE_CHALLENGE
} GameMode;

typedef enum{
	STATE_MENU,
	STATE_GAME_START,
	STATE_PLAYER_TURN,
	STATE_GAME_OVER
} GameState;

typedef struct{
	GameMode mode;
	GameState state;
	uint8_t current_player;
	// add score stuff
} GameContext;

typedef struct{
	GameState state;
	uint8_t current_player;
	uint8_t player1_letters;
	uint8_t player2_letters;
	uint8_t pressure;
	ShotScore turn_score;
} PigContext;


void pig_mode(PigContext *p_ctx);
//void shoot_around_mode(GameContext *ctx);

#endif /* GAME_MODE_H */
