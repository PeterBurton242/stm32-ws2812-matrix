/*
 * shot_classification.c
 *
 *  Created on: Nov 19, 2026
 *      Author: Peter
 */
#include "shot_classification.h"
#include "impact_detect.h"
#include "make_detect.h"


#define SHOT_WINDOW_MS		1000

static uint32_t last_make_time = 0;
static uint32_t last_miss_time = 0;

void Clear_Interrupts(void){
	Make_Detect_Update();
	Impact_Detection();

}

ShotResult Shot_Classification_Update(void){

	if(Make_Detect_Update() == MAKE_YES){
		return SHOT_MAKE;
	}
	else if (Impact_Detection() == IMPACT_YES){
		return SHOT_MISS;
	}
	else{
		return SHOT_NONE;
	}
}

void Score_Tracker_Update(ShotScore *shot_score){
	uint32_t now = HAL_GetTick();
	ShotResult shot = Shot_Classification_Update();

	if(shot == SHOT_MAKE){
		// check how recent the last miss was
		// increment only makes if it is within shot window
		if((now - last_make_time) > SHOT_WINDOW_MS){
			if((now - last_miss_time) < SHOT_WINDOW_MS){
				shot_score->makes++;
			}
			// otherwise increment both makes and attempts
			else{
				shot_score->makes++;
				shot_score->attempts++;
			}
			last_make_time = now;
		}
	}
	if(shot == SHOT_MISS){
		if(((now - last_miss_time) > SHOT_WINDOW_MS) && ((now - last_make_time) > SHOT_WINDOW_MS)){
			shot_score->attempts++;
			last_miss_time = now;
		}
	}
}

ShotResult Get_Last_Shot_Result(void){
	ShotResult last_shot = SHOT_NONE;
	uint32_t now = HAL_GetTick();

	if((now - last_make_time) < (now - last_miss_time)){
		last_shot = SHOT_MAKE;
	}
	else{
		last_shot = SHOT_MISS;
	}

	return last_shot;
}

