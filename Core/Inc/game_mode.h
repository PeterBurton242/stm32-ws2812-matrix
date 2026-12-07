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
	STATE_BEGIN,
	STATE_PLAYER_TURN,
	STATE_GAME_OVER
} GameState;

typedef struct{
	GameMode mode;
	GameState state;
	uint8_t current_player;
	// add score stuff
} GameContext;

#endif /* GAME_MODE_H */
