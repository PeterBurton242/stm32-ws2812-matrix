
#include "make_detect.h"
#include "VL53L1X_api.h"

#define MAKE_ADDR         0x52
#define MAKE_THRESHOLD_MM 224
#define MAKE_COOLDOWN_MS  300

static volatile uint8_t make_pending = 0;
uint16_t make_distance_mm = 0;

int Make_Detect_Init(void)
{
    int status;

    make_pending = 0;

    // Initialize VL53L1X
    status = VL53L1X_SensorInit(MAKE_ADDR);
    if (status != 0) return status;

    // Short distance mode
    status = VL53L1X_SetDistanceMode(MAKE_ADDR, 1);
    if (status != 0) return status;

    // Measurement timing
    status = VL53L1X_SetTimingBudgetInMs(MAKE_ADDR, 20);
    if (status != 0) return status;

    status = VL53L1X_SetInterMeasurementInMs(MAKE_ADDR, 25);
    if (status != 0) return status;

    // Configure GPIO1 to go LOW during interrupt
    status = VL53L1X_SetInterruptPolarity(MAKE_ADDR, 0);
    if (status != 0) return status;

    // Interrupt when distance is below 200 mm
    status = VL53L1X_SetDistanceThreshold(
        MAKE_ADDR,
        MAKE_THRESHOLD_MM,
        500,
        0,
        1
    );
    if (status != 0) return status;

    // Start continuous measurements
    status = VL53L1X_StartRanging(MAKE_ADDR);
    if (status != 0) return status;

    return 0;
}

// Called by STM32 EXTI callback
void Make_Detect_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_2)
    {
        make_pending = 1;
    }
}

// Called repeatedly from main loop
MakeResult Make_Detect_Update(void)
{
    if (!make_pending)
        return MAKE_NO;

    make_pending = 0;

    uint16_t distance;

    if (VL53L1X_GetDistance(MAKE_ADDR, &distance) == 0)
    {
        make_distance_mm = distance;

        if (distance < MAKE_THRESHOLD_MM)
        {
        	// Basketball detected
			VL53L1X_ClearInterrupt(MAKE_ADDR);
			return MAKE_YES;
        }
    }

    // Clear interrupt and rearm ranging
    VL53L1X_ClearInterrupt(MAKE_ADDR);
}

