#include "make_detect.h"
#include "VL53L1X_api.h"
#include "main.h"

// Sensor configuration
#define MAKE_ADDR                     0x52U
#define MAKE_THRESHOLD_MM             224U
#define MAKE_UPPER_THRESHOLD_MM       500U

#define MAKE_DISTANCE_MODE            1U
#define MAKE_TIMING_BUDGET_MS         20U
#define MAKE_MEASUREMENT_PERIOD_MS    25U

// Interrupt configuration
#define MAKE_INTERRUPT_PIN            GPIO_PIN_2
#define MAKE_INTERRUPT_POLARITY       0U
#define MAKE_THRESHOLD_WINDOW         0U
#define MAKE_INTERRUPT_NO_TARGET      0U

// Sensor timing and validation
#define MAKE_BOOT_TIMEOUT_MS          500U
#define MAKE_RETRY_INTERVAL_MS        20U
#define MAKE_VALID_RANGE_STATUS       0U

// Pending sensor interrupt
static volatile uint8_t make_pending = 0;

// Most recent distance measurement
static uint16_t make_distance_mm = 0;

// I2C error recovery
static uint8_t retry_pending = 0;
static uint32_t last_error_time = 0;

// Interrupt acknowledgment state
static uint8_t ack_pending = 0;
static MakeResult pending_result = MAKE_NO;


// Atomically read and clear the pending interrupt
static uint8_t Make_Consume_Pending(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    uint8_t pending = make_pending;

    make_pending = 0;

    __set_PRIMASK(primask);

    return pending;
}


// Wait for the sensor to finish booting
static int Make_Wait_For_Boot(void)
{
    uint8_t boot_state = 0;

    uint32_t start = HAL_GetTick();

    while(!boot_state){

        int status = VL53L1X_BootState(
            MAKE_ADDR,
            &boot_state
        );

        if(status != 0){
            return status;
        }

        if((HAL_GetTick() - start) >=
           MAKE_BOOT_TIMEOUT_MS){

            return -1;
        }

        if(!boot_state){

            HAL_Delay(2);
        }
    }

    return 0;
}


// Schedule a retry after a communication failure
static void Make_Schedule_Retry(void)
{
    retry_pending = 1;

    last_error_time = HAL_GetTick();
}


// Initialize the ToF sensor
int Make_Detect_Init(void)
{
    int status;

    // Initialize module state
    make_pending = 0;
    make_distance_mm = 0;

    retry_pending = 0;
    last_error_time = 0;

    ack_pending = 0;
    pending_result = MAKE_NO;

    // Verify that the sensor has booted
    status = Make_Wait_For_Boot();

    if(status != 0){
        return status;
    }

    // Initialize VL53L1X
    status = VL53L1X_SensorInit(MAKE_ADDR);

    if(status != 0){
        return status;
    }

    // Configure short distance mode
    status = VL53L1X_SetDistanceMode(
        MAKE_ADDR,
        MAKE_DISTANCE_MODE
    );

    if(status != 0){
        return status;
    }

    // Configure measurement timing budget
    status = VL53L1X_SetTimingBudgetInMs(
        MAKE_ADDR,
        MAKE_TIMING_BUDGET_MS
    );

    if(status != 0){
        return status;
    }

    // Configure measurement frequency
    status = VL53L1X_SetInterMeasurementInMs(
        MAKE_ADDR,
        MAKE_MEASUREMENT_PERIOD_MS
    );

    if(status != 0){
        return status;
    }

    // Configure active-low sensor interrupt
    status = VL53L1X_SetInterruptPolarity(
        MAKE_ADDR,
        MAKE_INTERRUPT_POLARITY
    );

    if(status != 0){
        return status;
    }

    // Configure below-threshold object detection
    status = VL53L1X_SetDistanceThreshold(
        MAKE_ADDR,
        MAKE_THRESHOLD_MM,
        MAKE_UPPER_THRESHOLD_MM,
        MAKE_THRESHOLD_WINDOW,
        MAKE_INTERRUPT_NO_TARGET
    );

    if(status != 0){
        return status;
    }

    // Clear any existing sensor interrupt
    status = VL53L1X_ClearInterrupt(MAKE_ADDR);

    if(status != 0){
        return status;
    }

    // Discard interrupts generated during configuration
    Make_Consume_Pending();

    // Start continuous distance measurements
    status = VL53L1X_StartRanging(MAKE_ADDR);

    if(status != 0){
        return status;
    }

    return 0;
}


// Called by the STM32 GPIO EXTI callback
void Make_Detect_EXTI_Callback(uint16_t GPIO_Pin)
{
    if(GPIO_Pin == MAKE_INTERRUPT_PIN){

        make_pending = 1;
    }
}


// Process a pending distance measurement
MakeResult Make_Detect_Update(void)
{
    uint32_t now = HAL_GetTick();

    // Wait before retrying a failed transaction
    if(retry_pending){

        if((now - last_error_time) <
           MAKE_RETRY_INTERVAL_MS){

            return MAKE_UNDEF;
        }
    }

    // Read a new measurement if no result is
    // currently awaiting acknowledgment
    if(!ack_pending){

        if(!Make_Consume_Pending()){

            return MAKE_NO;
        }

        VL53L1X_Result_t measurement = {0};

        int status = VL53L1X_GetResult(
            MAKE_ADDR,
            &measurement
        );

        if(status != 0){

            make_pending = 1;

            Make_Schedule_Retry();

            return MAKE_UNDEF;
        }

        // Default to an invalid measurement
        pending_result = MAKE_UNDEF;

        // Validate the measurement
        if(measurement.Status == MAKE_VALID_RANGE_STATUS){

            make_distance_mm = measurement.Distance;

            if(measurement.Distance < MAKE_THRESHOLD_MM){

                pending_result = MAKE_YES;
            }
            else{

                pending_result = MAKE_NO;
            }
        }

        // Measurement has been processed
        ack_pending = 1;
    }

    // Acknowledge the sensor interrupt
    int status = VL53L1X_ClearInterrupt(MAKE_ADDR);

    if(status != 0){

        Make_Schedule_Retry();

        return MAKE_UNDEF;
    }

    // Interrupt successfully acknowledged
    ack_pending = 0;
    retry_pending = 0;

    MakeResult result = pending_result;

    pending_result = MAKE_NO;

    return result;
}


// Return the most recent valid distance measurement
uint16_t Make_Detect_Get_Distance(void)
{
    return make_distance_mm;
}
