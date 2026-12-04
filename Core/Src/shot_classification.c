/*
 * shot_classification.c
 *
 *  Created on: Nov 19, 2026
 *      Author: Peter
 */
#include "shot_classification.h"
#include "impact_detect.h"
#include "make_detect.h"


#define MAKE_WINDOW_MS		600
#define SHOT_COOLDOWN_MS 	800

static uint32_t cooldown_start = 0;
static uint8_t cooldown_active = 0;

ShotResult Shot_Classification_Update(void){

    uint32_t now = HAL_GetTick();

    // Universal cooldown for all classified shots
    if (cooldown_active) {
        if (now - cooldown_start < SHOT_COOLDOWN_MS) {
            return SHOT_NONE;
        }
        Impact_Detection(); // clear remaining interrupt
        cooldown_active = 0;
    }

    // Detect a make without rim impact (swish)
    if (Make_Detection() == MAKE_YES){

        cooldown_start = HAL_GetTick();
        cooldown_active = 1;

        return SHOT_MAKE;
    }

    // Detect a rim impact
    if (Impact_Detection() == IMPACT_YES){

        uint32_t shot_event_start = HAL_GetTick();

        // Check whether the impact results in a make
        while (HAL_GetTick() - shot_event_start < MAKE_WINDOW_MS){

            if (Make_Detection() == MAKE_YES) {

                cooldown_start = HAL_GetTick();
                cooldown_active = 1;

                return SHOT_MAKE;
            }
        }

        cooldown_start = HAL_GetTick();
        cooldown_active = 1;

        return SHOT_MISS;
    }

    return SHOT_NONE;
}
