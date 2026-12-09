/*
 * FILE                 : sensor_data.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file defines and initializes the shared sensor data
 *     structure used by the device.
 */
#include <string.h>

#include "sensor_data.h"

SensorData sensorData;

/*
 * FUNCTION            : initializeValue
 * DESCRIPTION         :
 *     Initializes a sensor value string to the default placeholder.
 * PARAMETERS          :
 *     char *value : sensor value buffer to initialize
 * RETURNS             :
 *     void
 */
static void initializeValue(char *value)
{
    strcpy(value, "--");
}

/*
 * FUNCTION            : initializeSensorData
 * DESCRIPTION         :
 *     Initializes the shared sensor data structure and resets all
 *     stored sensor values to their default state.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void initializeSensorData(void)
{
    initializeValue(sensorData.shtTemperature);
    initializeValue(sensorData.humidity);

    initializeValue(sensorData.qmpTemperature);
    initializeValue(sensorData.pressure);
    initializeValue(sensorData.altitude);

    initializeValue(sensorData.accel);
    initializeValue(sensorData.gyro);

    initializeValue(sensorData.battery);
    initializeValue(sensorData.status);
}