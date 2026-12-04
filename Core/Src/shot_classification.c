/*
 * shot_classification.c
 *
 *  Created on: Nov 19, 2026
 *      Author: Peter
 */
#include "shot_classification.h"
#include "impact_detect.h"
#include "make_detect.h"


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


