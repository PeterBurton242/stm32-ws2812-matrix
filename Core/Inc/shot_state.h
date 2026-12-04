/*
 * shot_state.h
 *
 *  Created on: Dec 4, 2026
 *      Author: peterburton
 */

#ifndef SHOT_STATE_H
#define SHOT_STATE_H


typedef struct ShotScore{
	int8_t attempts;
	int8_t makes;
};

void Score_Tracker_Update(struct ShotScore *shot_score);

#endif /* INC_SHOT_STATE_H_ */
