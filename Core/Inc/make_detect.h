/*
 * make_detect.h
 *
 *  Created on: Nov 10, 2026
 *      Author: peterburton
 */

#ifndef	MAKE_DETECT_H
#define MAKE_DETECT_H

#include "main.h"

typedef enum {
	MAKE_NO = 0,
	MAKE_YES = 1,
	MAKE_UNDEF = 2
} MakeResult;

int Make_Detect_Init(void);
void Make_Detect_EXTI_Callback(uint16_t GPIO_Pin);
MakeResult Make_Detect_Update(void);

#endif

