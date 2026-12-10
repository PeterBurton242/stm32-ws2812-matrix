#ifndef MATRIX_H
#define MATRIX_H

#include "main.h"

#define MATRIX_WIDTH	22
#define MATRIX_HEIGHT	9


void Matrix_Test(void);
void Matrix_Set_Pixel(uint16_t x, uint16_t y, uint8_t red, uint8_t green, uint8_t blue);
void Matrix_Draw_String(const char *string, int16_t start_x, uint8_t red, uint8_t green, uint8_t blue);
void Matrix_Write_String(const char *string, uint8_t red, uint8_t green, uint8_t blue);
void Matrix_Display_Score(uint16_t score_1, uint16_t score_2);
#endif
