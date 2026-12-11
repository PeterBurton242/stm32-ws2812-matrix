#include "matrix.h"
#include "ws2812.h"
#include "font_library.h"
#include "main.h"

#include <stdio.h>
#include <string.h>

// Font configuration
#define GLYPH_WIDTH                 5
#define GLYPH_HEIGHT                7
#define CHARACTER_SPACING           1
#define CHARACTER_WIDTH             (GLYPH_WIDTH + CHARACTER_SPACING)

#define TEXT_Y_OFFSET               ((MATRIX_HEIGHT - GLYPH_HEIGHT) / 2)

// Scrolling configuration
#define SCROLL_REFRESH_RATE_MS      45U
#define MAX_DISPLAY_STRING_LENGTH   64U

// Scoreboard configuration
#define SCORE_MAX                   99U
#define SCORE_BRIGHTNESS            50U
#define SCORE_2_OFFSET              (MATRIX_WIDTH / 2)


// Scrolling animation context
typedef struct {

    char string[MAX_DISPLAY_STRING_LENGTH];

    uint8_t red;
    uint8_t green;
    uint8_t blue;

    int32_t scroll_x;
    uint16_t width;

    uint32_t last_update;

    uint8_t active;

} MatrixScrollContext;


static MatrixScrollContext scroll_ctx = {0};


// Convert matrix coordinates to a serpentine LED index
uint16_t Coordinate_to_Pixel(uint16_t x, uint16_t y)
{
    // Reject coordinates outside the matrix
    if(x >= MATRIX_WIDTH || y >= MATRIX_HEIGHT){
        return LED_COUNT;
    }

    // Even rows: left to right
    if((y % 2) == 0){

        return (MATRIX_WIDTH * y) + x;
    }

    // Odd rows: right to left
    return (MATRIX_WIDTH * y) + (MATRIX_WIDTH - 1 - x);
}


// Set an individual matrix pixel
void Matrix_Set_Pixel(uint16_t x,
                      uint16_t y,
                      uint8_t red,
                      uint8_t green,
                      uint8_t blue)
{
    uint16_t pix_num = Coordinate_to_Pixel(x, y);

    if(pix_num < LED_COUNT){

        WS2812_SetPixel(pix_num, red, green, blue);
    }
}


// Draw a single 5x7 glyph
static void Matrix_DrawGlyph(const uint8_t *glyph,
                             int32_t start_x,
                             int32_t start_y,
                             uint8_t red,
                             uint8_t green,
                             uint8_t blue)
{
    for(uint8_t row = 0; row < GLYPH_HEIGHT; row++){

        for(uint8_t col = 0; col < GLYPH_WIDTH; col++){

            // Check if the glyph pixel should be illuminated
            if(glyph[row] &
               (1U << (GLYPH_WIDTH - 1 - col))){

                int32_t x = start_x + col;
                int32_t y = start_y + row;

                // Clip pixels outside the matrix
                if(x >= 0 && x < MATRIX_WIDTH &&
                   y >= 0 && y < MATRIX_HEIGHT){

                    Matrix_Set_Pixel((uint16_t)x,
                                     (uint16_t)y,
                                     red, green, blue);
                }
            }
        }
    }
}


// Look up and draw a character
static void Matrix_Draw_Character(char character,
                                  int32_t start_x,
                                  uint8_t red,
                                  uint8_t green,
                                  uint8_t blue)
{
    // Skip characters completely outside the display
    if(start_x <= -GLYPH_WIDTH ||
       start_x >= MATRIX_WIDTH){

        return;
    }

    // Search the font library
    for(size_t i = 0;
        i < sizeof(FONT_5x7) / sizeof(FONT_5x7[0]);
        i++){

        if(FONT_5x7[i].character == character){

            Matrix_DrawGlyph(FONT_5x7[i].glyph,
                             start_x,
                             TEXT_Y_OFFSET,
                             red, green, blue);

            return;
        }
    }
}


// Calculate the width of a string in pixels
uint16_t Matrix_Calculate_String_Width(const char *string)
{
    if(string == NULL){
        return 0;
    }

    size_t length = strlen(string);

    if(length == 0){
        return 0;
    }

    // Prevent overflow of the uint16_t return value
    if(length > (UINT16_MAX + CHARACTER_SPACING)
                 / CHARACTER_WIDTH){

        return UINT16_MAX;
    }

    return (uint16_t)((length * CHARACTER_WIDTH)
                      - CHARACTER_SPACING);
}


// Draw a string into the LED drawing buffer
void Matrix_Draw_String(const char *string,
                        int32_t start_x,
                        uint8_t red,
                        uint8_t green,
                        uint8_t blue)
{
    if(string == NULL){
        return;
    }

    int32_t x = start_x;

    for(size_t i = 0; string[i] != '\0'; i++){

        // Remaining characters are outside the right edge
        if(x >= MATRIX_WIDTH){
            break;
        }

        // Only draw characters visible on the matrix
        if(x > -GLYPH_WIDTH){

            Matrix_Draw_Character(string[i],
                                  x,
                                  red, green, blue);
        }

        x += CHARACTER_WIDTH;
    }
}


// Stop the current scrolling animation
void Matrix_Stop_Scroll(void)
{
    scroll_ctx.active = 0;
}


// Check whether scrolling is active
uint8_t Matrix_Is_Scrolling(void)
{
    return scroll_ctx.active;
}


// Display a string or initialize a scrolling animation
void Matrix_Write_String(const char *string,
                         uint8_t red,
                         uint8_t green,
                         uint8_t blue)
{
    if(string == NULL){
        return;
    }

    // Cancel any previous animation
    Matrix_Stop_Scroll();

    // Store a local copy of the message
    snprintf(scroll_ctx.string,
             sizeof(scroll_ctx.string),
             "%s",
             string);

    scroll_ctx.width =
        Matrix_Calculate_String_Width(scroll_ctx.string);

    scroll_ctx.red = red;
    scroll_ctx.green = green;
    scroll_ctx.blue = blue;

    WS2812_Clear();

    // Display stationary text if it fits
    if(scroll_ctx.width <= MATRIX_WIDTH){

        Matrix_Draw_String(scroll_ctx.string,
                           0,
                           red, green, blue);

        WS2812_Show();

        return;
    }

    // Initialize scrolling from the right edge
    scroll_ctx.scroll_x = MATRIX_WIDTH - 1;
    scroll_ctx.last_update = HAL_GetTick();
    scroll_ctx.active = 1;

    // Draw the first scrolling frame
    Matrix_Draw_String(scroll_ctx.string,
                       scroll_ctx.scroll_x,
                       red, green, blue);

    WS2812_Show();
}


// Update the scrolling animation without blocking
void Matrix_Update(void)
{
    // Nothing to update
    if(!scroll_ctx.active){
        return;
    }

    uint32_t now = HAL_GetTick();

    // Check whether the next frame is due
    if((now - scroll_ctx.last_update) <
        SCROLL_REFRESH_RATE_MS){

        return;
    }

    // Wait for the previous frame to finish
    if(WS2812_Is_Busy()){
        return;
    }

    scroll_ctx.last_update = now;

    // Move the text one pixel to the left
    scroll_ctx.scroll_x--;

    WS2812_Clear();

    // Check whether the entire string has exited
    if(scroll_ctx.scroll_x <=
       -(int32_t)scroll_ctx.width){

        scroll_ctx.active = 0;

        WS2812_Show();

        return;
    }

    // Draw the next scrolling frame
    Matrix_Draw_String(scroll_ctx.string,
                       scroll_ctx.scroll_x,
                       scroll_ctx.red,
                       scroll_ctx.green,
                       scroll_ctx.blue);

    WS2812_Show();
}


// Display two scores side by side
void Matrix_Display_Score(uint16_t score_1,
                          uint16_t score_2)
{
    // Prevent scrolling from overwriting the scoreboard
    Matrix_Stop_Scroll();

    // Limit scores to two digits using wraparound
    score_1 %= (SCORE_MAX + 1U);
    score_2 %= (SCORE_MAX + 1U);

    char score1_string[3];
    char score2_string[3];

    snprintf(score1_string,
             sizeof(score1_string),
             "%u",
             (unsigned int)score_1);

    snprintf(score2_string,
             sizeof(score2_string),
             "%u",
             (unsigned int)score_2);

    WS2812_Clear();

    // First score in green
    Matrix_Draw_String(score1_string,
                       0,
                       0, SCORE_BRIGHTNESS, 0);

    // Second score in blue
    Matrix_Draw_String(score2_string,
                       SCORE_2_OFFSET,
                       0, 0, SCORE_BRIGHTNESS);

    WS2812_Show();
}


// Test the matrix display
void Matrix_Test(void)
{
    Matrix_Write_String("HELLO", 50, 0, 0);
}
