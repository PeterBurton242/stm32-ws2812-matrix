#ifndef SHOT_CLASSIFICATION_H
#define SHOT_CLASSIFICATION_H

#include <stdint.h>


// Finalized shot results
typedef enum {

    SHOT_NONE = 0,
    SHOT_MAKE,
    SHOT_MISS

} ShotResult;


// Score for the current game
typedef struct {

    uint16_t attempts;

    uint16_t makes;

} ShotScore;


// Reset the classifier between games
void Shot_Classification_Reset(void);


// Process and discard pending sensor events
void Clear_Interrupts(void);


// Process sensor events and return a finalized shot
ShotResult Shot_Classification_Update(void);


// Process sensor events and update a game score
ShotResult Score_Tracker_Update(ShotScore *shot_score);


// Return the most recent finalized shot
ShotResult Get_Last_Shot_Result(void);


// Check classification status
uint8_t Shot_Classification_Is_Pending(void);

uint8_t Shot_Classification_Is_Ready(void);


#endif
