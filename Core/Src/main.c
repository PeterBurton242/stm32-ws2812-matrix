/* USER CODE BEGIN Header */

/*
 * Smart Basketball Hoop
 *
 * Main application entry point.
 *
 * Initializes hardware peripherals and sensors,
 * dispatches external interrupts, and services
 * the cooperative application modules.
 */

/* USER CODE END Header */

#include "main.h"
#include "dma.h"
#include "i2c.h"
#include "tim.h"
#include "gpio.h"

/* USER CODE BEGIN Includes */

#include "user_button.h"
#include "ws2812.h"
#include "matrix.h"

#include "impact_detect.h"
#include "make_detect.h"
#include "shot_classification.h"

#include "game_manager.h"

/* USER CODE END Includes */


/* USER CODE BEGIN PV */

// Main application context
static ManagerContext game_manager_context;

// Initialization status for debugging
static volatile HAL_StatusTypeDef impact_init_status;
static volatile int make_init_status;

/* USER CODE END PV */


void SystemClock_Config(void);


/* USER CODE BEGIN PFP */

static void Application_Error(const char *message);

/* USER CODE END PFP */


/* USER CODE BEGIN 0 */

// Dispatch external GPIO interrupts
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    switch(GPIO_Pin){

        case GPIO_PIN_1:

            Impact_Detect_EXTI_Callback(GPIO_Pin);

            break;


        case GPIO_PIN_2:

            Make_Detect_EXTI_Callback(GPIO_Pin);

            break;


        case GPIO_PIN_13:

            User_Button_EXTI_Callback(GPIO_Pin);

            break;


        default:

            break;
    }
}


// Display an application initialization error
static void Application_Error(const char *message)
{
    Matrix_Stop_Scroll();

    Matrix_Write_String(message, 50, 0, 0);

    while(1){

        // Keep display animations operational
        Matrix_Update();

        WS2812_Update();

        // Repeat the diagnostic message
        if(!Matrix_Is_Scrolling() &&
           !WS2812_Is_Busy()){

            Matrix_Write_String(message, 50, 0, 0);
        }
    }
}

/* USER CODE END 0 */


int main(void)
{
    // Initialize STM32 HAL
    HAL_Init();

    // Configure system clock
    SystemClock_Config();


    // Initialize hardware peripherals
    MX_GPIO_Init();

    MX_DMA_Init();

    MX_TIM1_Init();

    MX_I2C1_Init();


    /* USER CODE BEGIN 2 */

    // Initialize the LED drawing buffer
    WS2812_Clear();

    WS2812_Show();


    // Initialize the accelerometer
    impact_init_status = Impact_Detect_Init();

    if(impact_init_status != HAL_OK){

        Application_Error("ACCEL ERROR");
    }


    // Initialize the time-of-flight sensor
    make_init_status = Make_Detect_Init();

    if(make_init_status != 0){

        Application_Error("TOF ERROR");
    }


    // Initialize shot classification
    Shot_Classification_Reset();

    // Service any pending startup sensor events
    Clear_Interrupts();

    // Discard any button presses during startup
    Consume_User_Button();

    // Initialize the application and game menu
    Manager_Init(&game_manager_context);

    /* USER CODE END 2 */


    /* USER CODE BEGIN WHILE */

    while(1){

        // Process button events and active gameplay
        Manager_Update(&game_manager_context);

        // Advance display animations
        Matrix_Update();

        // Manage LED DMA transmissions
        WS2812_Update();

        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
    }

    /* USER CODE END 3 */
}

void Error_Handler(void)
{
    __disable_irq();

    while(1){
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    // Configure the internal regulator voltage
    if(HAL_PWREx_ControlVoltageScaling(
        PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK){

        Error_Handler();
    }

    // Configure MSI oscillator and PLL
    RCC_OscInitStruct.OscillatorType =
        RCC_OSCILLATORTYPE_MSI;

    RCC_OscInitStruct.MSIState = RCC_MSI_ON;

    RCC_OscInitStruct.MSICalibrationValue = 0;

    RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_6;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;

    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_MSI;

    RCC_OscInitStruct.PLL.PLLM = 1;

    RCC_OscInitStruct.PLL.PLLN = 40;

    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;

    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;

    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;

    if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK){

        Error_Handler();
    }

    // Configure CPU, AHB and APB clocks
    RCC_ClkInitStruct.ClockType =
        RCC_CLOCKTYPE_HCLK   |
        RCC_CLOCKTYPE_SYSCLK |
        RCC_CLOCKTYPE_PCLK1  |
        RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource =
        RCC_SYSCLKSOURCE_PLLCLK;

    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;

    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if(HAL_RCC_ClockConfig(
        &RCC_ClkInitStruct,
        FLASH_LATENCY_4) != HAL_OK){

        Error_Handler();
    }
}
