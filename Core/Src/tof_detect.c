
#include "tof_detect.h"
#include "VL53L1X_api.h"

#define TOF_ADDR         0x52
#define TOF_THRESHOLD_MM 20
#define TOF_COOLDOWN_MS  300

static volatile uint8_t tof_pending = 0;

volatile uint32_t tof_interrupt_count = 0;
uint32_t tof_detection_count = 0;
uint16_t tof_distance_mm = 0;

static uint32_t last_detection_time = 0;
static uint8_t first_detection = 1;

int ToF_Detect_Init(void)
{
    int status;

    tof_pending = 0;
    tof_interrupt_count = 0;
    tof_detection_count = 0;
    first_detection = 1;

    // Initialize VL53L1X
    status = VL53L1X_SensorInit(TOF_ADDR);
    if (status != 0) return status;

    // Short distance mode
    status = VL53L1X_SetDistanceMode(TOF_ADDR, 1);
    if (status != 0) return status;

    // Measurement timing
    status = VL53L1X_SetTimingBudgetInMs(TOF_ADDR, 20);
    if (status != 0) return status;

    status = VL53L1X_SetInterMeasurementInMs(TOF_ADDR, 25);
    if (status != 0) return status;

    // Configure GPIO1 to go LOW during interrupt
    status = VL53L1X_SetInterruptPolarity(TOF_ADDR, 0);
    if (status != 0) return status;

    // Interrupt when distance is below 200 mm
    status = VL53L1X_SetDistanceThreshold(
        TOF_ADDR,
        TOF_THRESHOLD_MM,
        500,
        0,
        1
    );
    if (status != 0) return status;

    // Start continuous measurements
    status = VL53L1X_StartRanging(TOF_ADDR);
    if (status != 0) return status;

    return 0;
}

// Called by STM32 EXTI callback
void ToF_Detect_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_2)
    {
        tof_pending = 1;
        tof_interrupt_count++;
    }
}

// Called repeatedly from main loop
void ToF_Detect_Update(void)
{
    if (!tof_pending)
        return;

    tof_pending = 0;

    uint16_t distance;

    if (VL53L1X_GetDistance(TOF_ADDR, &distance) == 0)
    {
        tof_distance_mm = distance;

        uint32_t now = HAL_GetTick();

        if (distance < TOF_THRESHOLD_MM)
        {
            if (first_detection ||
                (now - last_detection_time >= TOF_COOLDOWN_MS))
            {
                last_detection_time = now;
                first_detection = 0;
                tof_detection_count++;

                // Basketball detected
            }
        }
    }

    // Clear interrupt and rearm ranging
    VL53L1X_ClearInterrupt(TOF_ADDR);
}

