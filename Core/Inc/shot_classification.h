/*
 * shot_classification.h
 *
 *  Created on: Nov 19, 2026
 *      Author: Peter
 */

#ifndef SHOT_CLASSIFICATION_H
#define SHOT_CLASSIFICATION_H

#include <stdint.h>

typedef enum{
	SHOT_MISS = 0,
	SHOT_MAKE = 1,
	SHOT_NONE = 3
} ShotResult;

typedef struct{
	int8_t attempts;
	int8_t makes;
} ShotScore;

ShotResult Shot_Classification_Update(void);
void Score_Tracker_Update(ShotScore *shot_score);
ShotResult Get_Last_Shot_Result(void);
void Clear_Interrupts(void);

#endif /* INC_SHOT_CLASSIFICATION_H_ */
