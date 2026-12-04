
#ifndef INC_TOF_DETECT_H_
#define INC_TOF_DETECT_H_

#include "main.h"
#include <stdint.h>

int ToF_Detect_Init(void);
void ToF_Detect_EXTI_Callback(uint16_t GPIO_Pin);
void ToF_Detect_Update(void);

extern volatile uint32_t tof_interrupt_count;
extern uint32_t tof_detection_count;
extern uint16_t tof_distance_mm;

#endif
