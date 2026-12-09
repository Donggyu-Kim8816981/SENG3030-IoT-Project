/*
 * FILE                 : shake_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file detects device shaking using accelerometer data.
 *     A detected shake unlocks the current display topic and triggers
 *     an audible ready notification.
 */
#include <M5Unified.h>

#include "shake_manager.h"
#include "display_manager.h"
#include "audio_manager.h"

#define SHAKE_THRESHOLD 2.4f
#define SHAKE_COOLDOWN_MS 1000UL

static unsigned long lastShakeTime = 0;

/*
 * FUNCTION            : setupShakeDetection
 * DESCRIPTION         :
 *     Initializes the shake detection state and verifies that the
 *     device IMU is available for accelerometer readings.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void setupShakeDetection(void)
{
    lastShakeTime = 0;

    if (M5.Imu.isEnabled())
    {
        Serial.println(
            "Shake detection ready"
        );
    }
    else
    {
        Serial.println(
            "IMU is not available"
        );
    }
}

/*
 * FUNCTION            : updateShakeDetection
 * DESCRIPTION         :
 *     Reads accelerometer data from the IMU and detects a shake.
 *     When a shake is detected, the display is unlocked and a ready
 *     beep is played.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void updateShakeDetection(void)
{
    float ax;
    float ay;
    float az;

    float movement;

    unsigned long currentTime;

    if (!isDisplayLocked())
    {
        return;
    }

    if (!M5.Imu.isEnabled())
    {
        return;
    }

    currentTime = millis();

    if (
        currentTime - lastShakeTime <
        SHAKE_COOLDOWN_MS
    )
    {
        return;
    }

    if (!M5.Imu.update())
    {
        return;
    }

    auto imuData =
        M5.Imu.getImuData();

    ax = imuData.accel.x;
    ay = imuData.accel.y;
    az = imuData.accel.z;

    // Sum of absolute acceleration values.
    movement =
        fabsf(ax) +
        fabsf(ay) +
        fabsf(az);

    if (
        movement >=
        SHAKE_THRESHOLD
    )
    {
        lastShakeTime =
            currentTime;

        Serial.println(
            "Shake detected"
        );

        unlockDisplay();

        playReadyBeep();

        Serial.println(
            "Display unlocked - waiting for next message"
        );
    }
}