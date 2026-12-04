/*
 * shot_state.c
 *
 *  Created on: Dec 4, 2026
 *      Author: peterburton
 */
#include "main.h"
#include "shot_state.h"
#include "shot_classification.h"


#define MAKE_WINDOW_MS		1000

static uint32_t last_make_time = 0;
static uint32_t last_miss_time = 0;

void Score_Tracker_Update(struct ShotScore *shot_score){
	uint32_t now = HAL_GetTick();
	ShotResult shot = Shot_Classification_Update();

	if(shot == SHOT_MAKE){
//		check how recent the last miss was
//		then incremnt only makes if is too soon
//		or both if not
		if((now - last_make_time) > MAKE_WINDOW_MS){
			if((now - last_miss_time) < MAKE_WINDOW_MS){ // maybe make longer
				shot_score->makes++;
			}
			else{
				shot_score->makes++;
				shot_score->attempts++;
			}
			last_make_time = now;
		}
	}
	if(shot == SHOT_MISS){
		if(((now - last_miss_time) > MAKE_WINDOW_MS) && ((now - last_make_time) > MAKE_WINDOW_MS)){
			shot_score->attempts++;
			last_miss_time = now;
		}
	}
}
