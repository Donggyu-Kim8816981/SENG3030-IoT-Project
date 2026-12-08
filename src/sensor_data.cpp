#include <string.h>

#include "sensor_data.h"

SensorData sensorData;

static void initializeValue(char *value)
{
    strcpy(value, "--");
}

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