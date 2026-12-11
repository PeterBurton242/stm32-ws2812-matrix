/*
 * shot_classification.c
 *
 * Created on: Nov 19, 2026
 * Author: Peter
 */

#include "shot_classification.h"
#include "impact_detect.h"
#include "make_detect.h"
#include "main.h"

#include <stddef.h>


// Shot classification timing
#define SHOT_CONFIRMATION_MS    1000U
#define SHOT_COOLDOWN_MS         350U


// Internal classification states
typedef enum {

    SHOT_STATE_IDLE = 0,
    SHOT_STATE_PENDING,
    SHOT_STATE_COOLDOWN

} ShotClassificationState;


// Internal classification context
typedef struct {

    ShotClassificationState state;

    uint32_t shot_start_time;

    uint32_t last_activity_time;

    ShotResult last_result;

    uint8_t make_uncertain;

} ShotClassificationContext;


// Shared classification context
static ShotClassificationContext shot_ctx = {
    .state = SHOT_STATE_IDLE,
    .shot_start_time = 0,
    .last_activity_time = 0,
    .last_result = SHOT_NONE,
    .make_uncertain = 0
};


// Reset all shot classification state
void Shot_Classification_Reset(void)
{
    shot_ctx.state = SHOT_STATE_IDLE;

    shot_ctx.shot_start_time = 0;

    shot_ctx.last_activity_time = 0;

    shot_ctx.last_result = SHOT_NONE;

    shot_ctx.make_uncertain = 0;
}


// Process and discard pending sensor events
// Used when gameplay is inactive
void Clear_Interrupts(void)
{
    Make_Detect_Update();

    Impact_Detection();
}


// Enter the cooldown state
static void Shot_Start_Cooldown(uint32_t now)
{
    shot_ctx.state = SHOT_STATE_COOLDOWN;

    shot_ctx.last_activity_time = now;

    shot_ctx.make_uncertain = 0;
}


// Finalize the current shot and start cooldown
static ShotResult Shot_Finalize(ShotResult result,
                                uint32_t now)
{
    shot_ctx.last_result = result;

    Shot_Start_Cooldown(now);

    return result;
}


// Process sensor events and classify a shot
ShotResult Shot_Classification_Update(void)
{
    // Always process both sensors, even during cooldown
    MakeResult make = Make_Detect_Update();

    ImpactResult impact = Impact_Detection();

    uint32_t now = HAL_GetTick();


    switch(shot_ctx.state){

        case SHOT_STATE_IDLE:

            // A valid ToF detection is immediately a make
            // This includes swishes and simultaneous impacts
            if(make == MAKE_YES){

                return Shot_Finalize(SHOT_MAKE, now);
            }

            // An impact indicates a potential shot
            if(impact == IMPACT_YES){

                shot_ctx.shot_start_time = now;

                shot_ctx.make_uncertain =
                    (make == MAKE_UNDEF);

                shot_ctx.state = SHOT_STATE_PENDING;
            }

            break;


        case SHOT_STATE_PENDING:

            // Record any uncertainty in ToF measurements
            if(make == MAKE_UNDEF){

                shot_ctx.make_uncertain = 1;
            }

            // A confirmed make takes priority over a miss
            if(make == MAKE_YES){

                return Shot_Finalize(SHOT_MAKE, now);
            }

            // Wait for the confirmation window to expire
            if((now - shot_ctx.shot_start_time) >=
               SHOT_CONFIRMATION_MS){

                // Do not count an uncertain shot as a miss
                if(shot_ctx.make_uncertain){

                    Shot_Start_Cooldown(now);

                    return SHOT_NONE;
                }

                // No make detected during confirmation
                return Shot_Finalize(SHOT_MISS, now);
            }

            // Additional impacts are part of the same shot
            break;


        case SHOT_STATE_COOLDOWN:

            // Restart the quiet interval if either sensor
            // detects additional activity
            if(make == MAKE_YES ||
               impact == IMPACT_YES){

                shot_ctx.last_activity_time = now;

                break;
            }

            // Do not rearm while sensor recovery is pending
            if(make == MAKE_UNDEF ||
               impact == IMPACT_UNDEF){

                shot_ctx.last_activity_time = now;

                break;
            }

            // Rearm after both sensors have been quiet
            if((now - shot_ctx.last_activity_time) >=
               SHOT_COOLDOWN_MS){

                shot_ctx.state = SHOT_STATE_IDLE;
            }

            break;


        default:

            // Recover from an invalid classification state
            Shot_Classification_Reset();

            break;
    }

    // No finalized shot during this iteration
    return SHOT_NONE;
}


// Update a game's score using finalized shot results
ShotResult Score_Tracker_Update(ShotScore *shot_score)
{
    if(shot_score == NULL){

        return SHOT_NONE;
    }

    ShotResult result = Shot_Classification_Update();

    if(result == SHOT_MAKE){

        shot_score->makes++;

        shot_score->attempts++;
    }

    else if(result == SHOT_MISS){

        shot_score->attempts++;
    }

    return result;
}


// Return the most recent finalized shot
ShotResult Get_Last_Shot_Result(void)
{
    return shot_ctx.last_result;
}


// Check whether a potential shot is being classified
uint8_t Shot_Classification_Is_Pending(void)
{
    return shot_ctx.state == SHOT_STATE_PENDING;
}


// Check whether the classifier is ready for another shot
uint8_t Shot_Classification_Is_Ready(void)
{
    return shot_ctx.state == SHOT_STATE_IDLE;
}
