/*
 * game_manager.h
 *
 *  Created on: Dec 9, 2026
 *      Author: peterburton
 */

#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include "game_mode.h"


typedef struct{
	GameMode mode;
	GameMode selected_game;
	uint8_t game_context_created;
	uint8_t	timer_set;
	uint32_t timer_start;
	GameContext shoot_around_context;
	PigContext pig_context;
	ChallengeContext challenge_context;
} ManagerContext;

void Manager_Init(ManagerContext* m_ctx);
void Manager_Update(ManagerContext* m_ctx);

#endif /* INC_GAME_MANAGER_H_ */
