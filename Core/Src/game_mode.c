/*
 * game_mode.c
 */

#include "game_mode.h"
#include "shot_classification.h"
#include "matrix.h"
#include "ws2812.h"
#include "impact_detect.h"
#include "make_detect.h"
#include "main.h"


// Game timing
#define GAME_ARMING_QUIET_MS       350U

#define PIG_FINAL_SCORE_MS         2000U

#define CHALLENGE_FINAL_GRID_MS    1000U
#define CHALLENGE_FINAL_SCORE_MS   2000U


// Display configuration
#define GAME_BRIGHTNESS            50U


// Challenge mode configuration
#define CHALLENGE_ROWS             5U
#define CHALLENGE_COLS             5U

#define CHALLENGE_TOTAL_SHOTS	(CHALLENGE_ROWS * CHALLENGE_COLS)

#define CHALLENGE_SPACING          2U
#define CHALLENGE_X_OFFSET         7U


/* ==================================================
 * Shared game helpers
 * ================================================== */


// Check whether the current display update is complete
static uint8_t Game_Display_Is_Complete(void)
{
    return !Matrix_Is_Scrolling() && !WS2812_Is_Busy();
}


// Wait for a quiet sensor interval before gameplay
static uint8_t Game_Arm_Sensors(uint32_t *timer_start)
{
    MakeResult make = Make_Detect_Update();
    ImpactResult impact = Impact_Detection();
    uint32_t now = HAL_GetTick();

    // Restart timer whenever sensor activity is detected
    if(make != MAKE_NO || impact != IMPACT_NO){
        *timer_start = now;
        return 0;
    }

    // Check whether the quiet interval has elapsed
    if((now - *timer_start) < GAME_ARMING_QUIET_MS){
        return 0;
    }

    // Begin gameplay with a clean classifier
    Shot_Classification_Reset();
    return 1;
}


/* ==================================================
 * Shoot Around mode
 * ================================================== */


void Shoot_Around_Mode(GameContext *ctx)
{
    switch(ctx->state){

        case STATE_GAME_START:

            ctx->shot_score.attempts = 0;
            ctx->shot_score.makes = 0;
            ctx->game_complete = 0;

            Matrix_Display_Score(0, 0);

            ctx->timer_start = HAL_GetTick();
            ctx->state = STATE_ARMING;
            break;

        case STATE_ARMING:

            if(Game_Arm_Sensors(&ctx->timer_start)){
                ctx->state = STATE_PLAYER_TURN;
            }
            break;

        case STATE_PLAYER_TURN:

            // Update the display only when a shot
            // has been finalized
            if(Score_Tracker_Update(&ctx->shot_score) != SHOT_NONE){
                Matrix_Display_Score(ctx->shot_score.makes, ctx->shot_score.attempts);
            }
            break;


        case STATE_GAME_COMPLETE:

            ctx->game_complete = 1;
            break;

        default:

            ctx->state = STATE_GAME_COMPLETE;
            ctx->game_complete = 1;
            break;
    }
}


/* ==================================================
 * PIG mode helpers
 * ================================================== */


// Convert the letter count into a displayed PIG score
static const char *Get_Pig_Score(uint8_t letters)
{
    switch(letters){
        case 0:
            return "---";

        case 1:
            return "P--";

        case 2:
            return "PI-";

        case 3:
            return "PIG";

        default:
            return "ERR";
    }
}


// Display the current player and their PIG score
static void Display_Pig_Score(PigContext *ctx)
{
    const char *player;
    const char *letters;

    if(ctx->current_player == 1){
        player = "1";
        letters = Get_Pig_Score(ctx->player1_letters);
    }
    else{
        player = "2";
        letters = Get_Pig_Score(ctx->player2_letters);
    }

    Matrix_Stop_Scroll();
    WS2812_Clear();
    // Display the current player in green
    Matrix_Draw_String(player, 0, 0, GAME_BRIGHTNESS, 0);
    // Display the player's letters in purple
    Matrix_Draw_String(letters, 5, GAME_BRIGHTNESS, 0, GAME_BRIGHTNESS);
    WS2812_Show();
}


// Process the rules of a finalized PIG shot
static void Pig_Process_Shot(PigContext *ctx, ShotResult result)
{
    if(result == SHOT_MAKE){
        ctx->pressure = !ctx->pressure;
    }

    else if(result == SHOT_MISS){
        // Only assign a letter when under pressure
        if(ctx->pressure){
            if(ctx->current_player == 1){
                ctx->player1_letters++;
            }
            else{
                ctx->player2_letters++;
            }
            ctx->pressure = 0;
        }
    }
    // Determine whether either player has lost
    if(ctx->player1_letters >= 3){
        ctx->winner = 2;
    }
    else if(ctx->player2_letters >= 3){
        ctx->winner = 1;
    }
}


/* ==================================================
 * PIG mode
 * ================================================== */


void Pig_Mode(PigContext *ctx)
{
    switch(ctx->state){

        case STATE_GAME_START:

            ctx->player1_letters = 0;
            ctx->player2_letters = 0;

            ctx->current_player = 1;
            ctx->pressure = 0;

            ctx->winner = 0;
            ctx->game_complete = 0;

            Matrix_Write_String("GAME START", 0, GAME_BRIGHTNESS, 0);

            ctx->state = STATE_START_MESSAGE;
            break;

        case STATE_START_MESSAGE:

            Clear_Interrupts();

            if(Game_Display_Is_Complete()){

                Display_Pig_Score(ctx);
                ctx->timer_start = HAL_GetTick();
                ctx->state = STATE_ARMING;
            }
            break;

        case STATE_ARMING:

            if(Game_Arm_Sensors(&ctx->timer_start)){
                ctx->state = STATE_PLAYER_TURN;
            }
            break;

        case STATE_PLAYER_TURN:
        {
            ShotResult result = Shot_Classification_Update();
            // Wait for a finalized shot
            if(result == SHOT_NONE){
                break;
            }
            Pig_Process_Shot(ctx, result);
            // Check whether the game has ended
            if(ctx->winner != 0){
                Display_Pig_Score(ctx);

                ctx->timer_start = HAL_GetTick();
                ctx->state = STATE_RESULT_DELAY;
                break;
            }
            // Switch to the next player
            ctx->current_player = (ctx->current_player == 1) ? 2 : 1;
            Display_Pig_Score(ctx);
            break;
        }

        case STATE_RESULT_DELAY:

            Clear_Interrupts();
            // Keep the losing player's score visible
            if((HAL_GetTick() - ctx->timer_start) >= PIG_FINAL_SCORE_MS){
                ctx->state = STATE_GAME_OVER;
            }
            break;


        case STATE_GAME_OVER:

            Clear_Interrupts();
            Matrix_Write_String("GAME OVER", GAME_BRIGHTNESS, 0, 0);
            ctx->state = STATE_GAME_OVER_MESSAGE;
            break;

        case STATE_GAME_OVER_MESSAGE:

            Clear_Interrupts();
            if(Game_Display_Is_Complete()){
                if(ctx->winner == 1){
                    Matrix_Write_String("PLAYER 1 WINS", 0, GAME_BRIGHTNESS, 0);
                }
                else{
                    Matrix_Write_String("PLAYER 2 WINS", 0, GAME_BRIGHTNESS, 0);
                }
                ctx->state = STATE_WINNER_MESSAGE;
            }
            break;

        case STATE_WINNER_MESSAGE:

            Clear_Interrupts();
            if(Game_Display_Is_Complete()){
                ctx->state = STATE_GAME_COMPLETE;
                ctx->game_complete = 1;
            }
            break;

        case STATE_GAME_COMPLETE:

            Clear_Interrupts();
            ctx->game_complete = 1;
            break;

        default:

            ctx->state = STATE_GAME_COMPLETE;
            ctx->game_complete = 1;
            break;
    }
}


/* ==================================================
 * Challenge mode helpers
 * ================================================== */


// Display the initial 5x5 challenge grid
static void Display_Challenge_Mode_Box(void)
{
    Matrix_Stop_Scroll();

    WS2812_Clear();

    for(uint8_t row = 0;
        row < CHALLENGE_ROWS;
        row++){

        for(uint8_t col = 0;
            col < CHALLENGE_COLS;
            col++){

            uint16_t x =
                CHALLENGE_X_OFFSET +
                col * CHALLENGE_SPACING;

            uint16_t y =
                row * CHALLENGE_SPACING;

            Matrix_Set_Pixel(
                x,
                y,
                0, 0, GAME_BRIGHTNESS
            );
        }
    }

    WS2812_Show();
}


// Update an individual challenge shot indicator
static void Update_Challenge_Pixel(uint8_t shot_number, ShotResult result)
{
    // Protect against an invalid shot index
    if(shot_number >= CHALLENGE_TOTAL_SHOTS){
        return;
    }

    uint16_t x = CHALLENGE_X_OFFSET + (shot_number % CHALLENGE_COLS) * CHALLENGE_SPACING;
    uint16_t y = (shot_number / CHALLENGE_COLS) * CHALLENGE_SPACING;

    if(result == SHOT_MAKE){
        // Green represents a made shot
        Matrix_Set_Pixel(x, y, 0, GAME_BRIGHTNESS, 0);
    }
    else if(result == SHOT_MISS){
        // Red represents a missed shot
        Matrix_Set_Pixel(x, y, GAME_BRIGHTNESS, 0, 0);
    }
    else{
        return;
    }
    WS2812_Show();
}


/* ==================================================
 * Challenge mode
 * ================================================== */


void Challange_Mode(ChallengeContext *ctx)
{
    switch(ctx->state){

        case STATE_GAME_START:

            ctx->shot_number = 0;
            ctx->makes = 0;

            ctx->game_complete = 0;

            Display_Challenge_Mode_Box();

            ctx->timer_start = HAL_GetTick();

            ctx->state = STATE_ARMING;

            break;

        case STATE_ARMING:

            if(Game_Arm_Sensors(&ctx->timer_start)){

                ctx->state = STATE_PLAYER_TURN;
            }

            break;

        case STATE_PLAYER_TURN:
        {
            ShotResult result =
                Shot_Classification_Update();

            if(result == SHOT_NONE){

                break;
            }

            // Prevent an invalid shot index
            if(ctx->shot_number >= CHALLENGE_TOTAL_SHOTS){

                ctx->state = STATE_GAME_OVER;

                break;
            }

            // Update the make counter
            if(result == SHOT_MAKE){

                ctx->makes++;
            }

            // Update the corresponding grid pixel
            Update_Challenge_Pixel(
                ctx->shot_number,
                result
            );

            ctx->shot_number++;

            // Check whether all 25 shots are complete
            if(ctx->shot_number >= CHALLENGE_TOTAL_SHOTS){

                ctx->timer_start = HAL_GetTick();

                ctx->state = STATE_RESULT_DELAY;
            }

            break;
        }

        case STATE_RESULT_DELAY:

            Clear_Interrupts();

            // Keep the completed shot grid visible
            if((HAL_GetTick() - ctx->timer_start) >=
               CHALLENGE_FINAL_GRID_MS){

                ctx->state = STATE_GAME_OVER;
            }

            break;

        case STATE_GAME_OVER:

            Clear_Interrupts();

            // Display total makes and attempts
            Matrix_Display_Score(
                ctx->makes,
                CHALLENGE_TOTAL_SHOTS
            );

            ctx->timer_start = HAL_GetTick();

            ctx->state = STATE_GAME_OVER_MESSAGE;

            break;

        case STATE_GAME_OVER_MESSAGE:

            Clear_Interrupts();

            // Keep the final score visible
            if((HAL_GetTick() - ctx->timer_start) >=
               CHALLENGE_FINAL_SCORE_MS){

                ctx->state = STATE_GAME_COMPLETE;

                ctx->game_complete = 1;
            }

            break;

        case STATE_GAME_COMPLETE:

            Clear_Interrupts();

            ctx->game_complete = 1;

            break;

        default:

            ctx->state = STATE_GAME_COMPLETE;

            ctx->game_complete = 1;

            break;
    }
}
