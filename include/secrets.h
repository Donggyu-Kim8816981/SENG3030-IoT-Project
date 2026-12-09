/*
 * FILE                 : secrets.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     Per-device settings. Replace the placeholder text with your own
 *     Wi-Fi network and MQTT login before building.
 */
#ifndef SECRETS_H
#define SECRETS_H

// Wi-Fi network the device connects to
#define WIFI_SSID "WIFI_NAME_HERE"
#define WIFI_PASSWORD "WIFI_PASSWORD_HERE"

// MQTT login of this device; the username is also the device name
// used in its topics (SENG3030/Friday/<username>/...)
#define MQTT_USERNAME "MQTT_USERNAME_HERE"
#define MQTT_PASSWORD "MQTT_PASSWORD_HERE"

// Username of the Control Panel whose subscribe / unsubscribe
// commands this device obeys:
// SENG3030/Friday/<CONTROLLER_USERNAME>/<MQTT_USERNAME>/subscribe
#define CONTROLLER_USERNAME "cchien0616"

#endif
