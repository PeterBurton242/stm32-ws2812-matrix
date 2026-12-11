#ifndef MAKE_DETECT_H
#define MAKE_DETECT_H

#include <stdint.h>

// Make detection results
typedef enum {

    MAKE_UNDEF = 0,
    MAKE_NO,
    MAKE_YES

} MakeResult;


// Initialize the ToF sensor
int Make_Detect_Init(void);

// Process the external interrupt
void Make_Detect_EXTI_Callback(uint16_t GPIO_Pin);

// Check for a new valid make detection
MakeResult Make_Detect_Update(void);

// Get the last valid distance measurement in mm
uint16_t Make_Detect_Get_Distance(void);

#endif
