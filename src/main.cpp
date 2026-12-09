/*
 * FILE                 : main.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file contains the main control logic for the IoT device.
 *     It initializes the display, audio, MQTT communication,
 *     subscription storage, message storage, and shake detection,
 *     and continuously updates each component during operation.
 */

#include <M5Unified.h>

#include "sensor_data.h"
#include "display_manager.h"
#include "audio_manager.h"
#include "mqtt_manager.h"
#include "subscription_manager.h"
#include "message_store.h"
#include "shake_manager.h"


void setup(void)
{
    auto cfg = M5.config();

    M5.begin(cfg);

    Serial.begin(115200);

    Serial.println(
        "***** Starting Setup *****"
    );


    initializeSensorData();

    initializeSubscriptions();

    initializeMessageStore();


    setupDisplay();

    showConnectingMessage();

    setupAudio();

    setupShakeDetection();

    setupWifi();

    setupMqtt();

    connectToMqttBroker();
}


void loop(void)
{
    M5.update();

    updateMqtt();

    updateAudio();

    updateShakeDetection();

    updateDisplay();
}