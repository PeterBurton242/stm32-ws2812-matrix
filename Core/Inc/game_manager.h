#ifndef GAME_MANAGER_H
#define GAME_MANAGER_H

#include <stdint.h>

#include "game_mode.h"


// Overall application modes
typedef enum {

    MENU = 0,

    SHOOT_AROUND,

    PIG,

    CHALLENGE

} GameMode;


// Game manager context
typedef struct {

    // Current application mode
    GameMode mode;

    // Currently selected menu option
    GameMode selected_game;

    // Game selection timer
    uint32_t timer_start;

    // Individual game contexts
    GameContext shoot_around_context;

    PigContext pig_context;

    ChallengeContext challenge_context;

} ManagerContext;


// Initialize the game manager
void Manager_Init(ManagerContext *ctx);


// Update the active application mode
void Manager_Update(ManagerContext *ctx);


#endif
