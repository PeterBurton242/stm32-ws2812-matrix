/*
 * game_manager.c
 */

#include "game_manager.h"
#include "game_mode.h"
#include "matrix.h"
#include "ws2812.h"
#include "user_button.h"
#include "shot_classification.h"
#include "main.h"


// Menu configuration
#define MENU_TIMEOUT_MS       3000U

#define MENU_BRIGHTNESS       50U


/* ==================================================
 * Menu helpers
 * ================================================== */


// Return the next selectable game mode
static GameMode Next_Game_Mode(GameMode current_mode)
{
    switch(current_mode){
        case SHOOT_AROUND:

            return PIG;

        case PIG:

            return CHALLENGE;

        case CHALLENGE:

            return SHOOT_AROUND;

        default:

            return SHOOT_AROUND;

    }
}


// Display the currently selected game
static void Display_Selected_Mode(GameMode selected_game)
{
    switch(selected_game){

        case SHOOT_AROUND:

            Matrix_Write_String("SHOOT AROUND", 0, 0, MENU_BRIGHTNESS);
            break;

        case PIG:

            Matrix_Write_String("PIG", MENU_BRIGHTNESS, 0, MENU_BRIGHTNESS);
            break;

        case CHALLENGE:

            Matrix_Write_String("CHALLENGE", MENU_BRIGHTNESS, MENU_BRIGHTNESS, 0);
            break;

        default:

            Matrix_Write_String("ERROR", MENU_BRIGHTNESS, 0, 0);
            break;
    }
}


/* ==================================================
 * State transitions
 * ================================================== */


// Return to the game selection menu
static void Manager_Enter_Menu(ManagerContext *ctx)
{
    // Cancel any active game animation
    Matrix_Stop_Scroll();

    // Reset unfinished shot classification
    Shot_Classification_Reset();

    // Enter menu mode
    ctx->mode = MENU;

    // Display selected game
    Display_Selected_Mode(ctx->selected_game);

    // Start the game selection timer
    ctx->timer_start = HAL_GetTick();
}


// Initialize and enter the selected game
static void Manager_Start_Game(ManagerContext *ctx)
{
    // Stop the menu animation
    Matrix_Stop_Scroll();

    // Reset classification before gameplay
    Shot_Classification_Reset();

    switch(ctx->selected_game){

        case SHOOT_AROUND:

            // Reset the Shoot Around context
            ctx->shoot_around_context =
                (GameContext){0};

            ctx->shoot_around_context.state =
                STATE_GAME_START;

            ctx->mode = SHOOT_AROUND;

            break;


        case PIG:

            // Reset the PIG context
            ctx->pig_context =
                (PigContext){0};

            ctx->pig_context.state =
                STATE_GAME_START;

            ctx->mode = PIG;

            break;


        case CHALLENGE:

            // Reset the Challenge context
            ctx->challenge_context =
                (ChallengeContext){0};

            ctx->challenge_context.state =
                STATE_GAME_START;

            ctx->mode = CHALLENGE;

            break;


        default:

            // Recover from an invalid selection
            ctx->selected_game = SHOOT_AROUND;

            Manager_Enter_Menu(ctx);

            break;
    }
}


/* ==================================================
 * Menu update
 * ================================================== */


// Handle game selection and automatic game entry
static void Manager_Update_Menu(ManagerContext *ctx,
                                uint8_t button_pressed)
{
    // Service sensor interrupts while gameplay
    // is inactive
    Clear_Interrupts();

    // Cycle to the next selectable game
    if(button_pressed){

        ctx->selected_game =
            Next_Game_Mode(ctx->selected_game);

        // Start the new menu animation
        Display_Selected_Mode(ctx->selected_game);

        // Restart the selection timer
        ctx->timer_start = HAL_GetTick();

        return;
    }

    uint32_t now = HAL_GetTick();

    // Wait for the game selection timeout
    if((now - ctx->timer_start) < MENU_TIMEOUT_MS){

        return;
    }

    // Allow the selected game name to finish displaying
    if(Matrix_Is_Scrolling() || WS2812_Is_Busy()){

        return;
    }

    // Enter the selected game
    Manager_Start_Game(ctx);
}


/* ==================================================
 * Public manager functions
 * ================================================== */


// Initialize the game manager
void Manager_Init(ManagerContext *ctx)
{
    // Initialize all manager and game variables
    *ctx = (ManagerContext){0};

    // Select Shoot Around by default
    ctx->selected_game = SHOOT_AROUND;

    // Enter the menu
    Manager_Enter_Menu(ctx);
}


// Update the current application mode
void Manager_Update(ManagerContext *ctx)
{
    // Consume the button event exactly once
    uint8_t button_pressed = Consume_User_Button();

    // Handle a button press during gameplay
    if(ctx->mode != MENU && button_pressed){

        Manager_Enter_Menu(ctx);

        // Prevent this button press from also
        // changing the menu selection
        return;
    }

    switch(ctx->mode){

        case MENU:

            Manager_Update_Menu(
                ctx,
                button_pressed
            );

            break;


        case SHOOT_AROUND:

            // Update only the active game
            Shoot_Around_Mode(
                &ctx->shoot_around_context
            );

            // Check whether the active game finished
            if(ctx->shoot_around_context.game_complete){

                Manager_Enter_Menu(ctx);
            }

            break;


        case PIG:

            Pig_Mode(
                &ctx->pig_context
            );

            if(ctx->pig_context.game_complete){

                Manager_Enter_Menu(ctx);
            }

            break;


        case CHALLENGE:

            Challange_Mode(
                &ctx->challenge_context
            );

            if(ctx->challenge_context.game_complete){

                Manager_Enter_Menu(ctx);
            }

            break;


        default:

            // Recover from an invalid application mode
            ctx->selected_game = SHOOT_AROUND;

            Manager_Enter_Menu(ctx);

            break;
    }
}
