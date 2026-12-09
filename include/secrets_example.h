/*
 * FILE                 : secrets_example.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     Template for the per-device settings. Copy this file to
 *     include/secrets.h (which git ignores) and fill in your own
 *     Wi-Fi network and MQTT login. Nothing here is committed with
 *     real values.
 */
#ifndef SECRETS_H
#define SECRETS_H

// Wi-Fi network the device connects to
#define WIFI_SSID ""
#define WIFI_PASSWORD ""

// MQTT login of this device; the username is also the device name
// used in its topics (SENG3030/Friday/<username>/...)
#define MQTT_USERNAME ""
#define MQTT_PASSWORD ""

// Username of the Control Panel whose subscribe / unsubscribe
// commands this device obeys:
// SENG3030/Friday/<CONTROLLER_USERNAME>/<MQTT_USERNAME>/subscribe
#define CONTROLLER_USERNAME "cchien0616"

#endif
