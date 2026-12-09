/*
 * FILE                 : main.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file contains the main control logic for the IoT device.
 *     It initializes the display, sensor publishing, microphone,
 *     audio, MQTT communication, subscription storage, message
 *     storage, and shake detection, and continuously updates each
 *     component during operation.
 */

#include <M5Unified.h>

#include "sensor_data.h"
#include "display_manager.h"
#include "audio_manager.h"
#include "mqtt_manager.h"
#include "subscription_manager.h"
#include "message_store.h"
#include "shake_manager.h"
#include "sensor_publisher.h"
#include "mic_manager.h"

/*
 * FUNCTION            : setup
 * DESCRIPTION         :
 *     Initializes the device hardware and software components,
 *     including the display, sensor publishing, microphone, audio,
 *     shake detection, Wi-Fi, MQTT, subscription storage, and
 *     message storage.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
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

    // status bar and green / blue background
    setupSensorPublisher();

    showConnectingMessage();

    setupAudio();

    setupMic();

    setupShakeDetection();

    setupWifi();

    setupMqtt();

    connectToMqttBroker();
}

/*
 * FUNCTION            : loop
 * DESCRIPTION         :
 *     Continuously updates the device state by processing MQTT
 *     communication, sensor publishing, microphone recording and
 *     sending, audio playback, shake detection, and display updates.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void loop(void)
{
    M5.update();

    updateMqtt();

    updateSensorPublisher();

    updateMic();

    updateAudio();

    updateShakeDetection();

    updateDisplay();
}