#ifndef MATRIX_H
#define MATRIX_H

#include <stdint.h>

// Matrix dimensions
#define MATRIX_WIDTH     22
#define MATRIX_HEIGHT     9

// Pixel functions
uint16_t Coordinate_to_Pixel(uint16_t x,
                             uint16_t y);

void Matrix_Set_Pixel(uint16_t x,
                      uint16_t y,
                      uint8_t red,
                      uint8_t green,
                      uint8_t blue);

// Text functions
uint16_t Matrix_Calculate_String_Width(
    const char *string);

void Matrix_Draw_String(const char *string,
                        int32_t start_x,
                        uint8_t red,
                        uint8_t green,
                        uint8_t blue);

void Matrix_Write_String(const char *string,
                         uint8_t red,
                         uint8_t green,
                         uint8_t blue);

// Animation functions
void Matrix_Update(void);

void Matrix_Stop_Scroll(void);

uint8_t Matrix_Is_Scrolling(void);

// Scoreboard functions
void Matrix_Display_Score(uint16_t score_1,
                          uint16_t score_2);

// Hardware testing
void Matrix_Test(void);

#endif
