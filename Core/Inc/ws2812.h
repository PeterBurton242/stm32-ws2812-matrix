#ifndef WS2812_H
#define WS2812_H

#include <stdint.h>

#define LED_COUNT 198U

void WS2812_SetPixel(uint16_t index, uint8_t r, uint8_t g, uint8_t b);
void WS2812_Show(void);
void WS2812_Clear(void);
void WS2812_Update(void);
uint8_t WS2812_Is_Busy(void);

#endif
