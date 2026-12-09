/*
 * FILE                 : mqtt_manager.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to manage Wi-Fi and
 *     MQTT communication for the IoT device.
 */
#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

void setupWifi(void);

void setupMqtt(void);

void connectToMqttBroker(void);

void updateMqtt(void);

#endif