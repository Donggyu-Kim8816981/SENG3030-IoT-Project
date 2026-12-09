/*
 * FILE                 : mqtt_manager.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to manage Wi-Fi and
 *     MQTT communication for the IoT device, including the shared
 *     publish functions used by the sensor and microphone modules.
 */
#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>

// Every topic of the class lives under this root. The broker refuses
// topics outside of it, so the Control Panel commands use it as well.
#define MQTT_TOPIC_ROOT "SENG3030/Friday"

int isMqttConnected(void);

int publishMqttText(
    const char *topic,
    const char *text
);

int publishMqttBytes(
    const char *topic,
    const uint8_t *payload,
    unsigned int length
);

void setupWifi(void);

void setupMqtt(void);

void connectToMqttBroker(void);

void updateMqtt(void);

#endif