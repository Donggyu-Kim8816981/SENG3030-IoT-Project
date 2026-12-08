#ifndef SENSOR_DATA_H
#define SENSOR_DATA_H

#define SENSOR_VALUE_LENGTH 64

typedef struct
{
    char shtTemperature[SENSOR_VALUE_LENGTH];
    char humidity[SENSOR_VALUE_LENGTH];

    char qmpTemperature[SENSOR_VALUE_LENGTH];
    char pressure[SENSOR_VALUE_LENGTH];
    char altitude[SENSOR_VALUE_LENGTH];

    char accel[SENSOR_VALUE_LENGTH];
    char gyro[SENSOR_VALUE_LENGTH];

    char battery[SENSOR_VALUE_LENGTH];
    char status[SENSOR_VALUE_LENGTH];

} SensorData;

extern SensorData sensorData;

void initializeSensorData(void);

#endif