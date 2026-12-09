/*
 * FILE                 : sensor_publisher.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to send all sensor data
 *     to the MQTT server every second, toggled by the power button.
 */
#ifndef SENSOR_PUBLISHER_H
#define SENSOR_PUBLISHER_H

void setupSensorPublisher(void);

void updateSensorPublisher(void);

#endif
