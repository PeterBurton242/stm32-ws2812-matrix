#ifndef IMPACT_DETECT_H
#define IMPACT_DETECT_H

#include "stm32l4xx_hal.h"
#include <stdint.h>

// Impact detection results
typedef enum {

    IMPACT_UNDEF = 0,
    IMPACT_NO,
    IMPACT_YES

} ImpactResult;


// Initialize impact detection
HAL_StatusTypeDef Impact_Detect_Init(void);

// Process the external interrupt
void Impact_Detect_EXTI_Callback(uint16_t GPIO_Pin);

// Check for a new impact
ImpactResult Impact_Detection(void);

#endif
