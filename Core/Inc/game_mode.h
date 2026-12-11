#ifndef GAME_MODE_H
#define GAME_MODE_H

#include <stdint.h>

#include "shot_classification.h"


// Shared game states
typedef enum {

    STATE_GAME_START = 0,

    STATE_START_MESSAGE,

    STATE_ARMING,

    STATE_PLAYER_TURN,

    STATE_RESULT_DELAY,

    STATE_GAME_OVER,

    STATE_GAME_OVER_MESSAGE,

    STATE_WINNER_MESSAGE,

    STATE_GAME_COMPLETE

} GameState;


// Shoot Around context
typedef struct {

    GameState state;

    ShotScore shot_score;

    uint8_t game_complete;

    uint32_t timer_start;

} GameContext;


// PIG context
typedef struct {

    GameState state;

    uint8_t player1_letters;

    uint8_t player2_letters;

    uint8_t current_player;

    uint8_t pressure;

    uint8_t winner;

    uint8_t game_complete;

    uint32_t timer_start;

} PigContext;


// Challenge context
typedef struct {

    GameState state;

    uint8_t shot_number;

    uint8_t makes;

    uint8_t game_complete;

    uint32_t timer_start;

} ChallengeContext;


// Game mode functions
void Shoot_Around_Mode(GameContext *ctx);

void Pig_Mode(PigContext *ctx);

void Challange_Mode(ChallengeContext *ctx);


#endif
