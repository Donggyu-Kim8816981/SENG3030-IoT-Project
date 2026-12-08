#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

void setupWifi(void);

void setupMqtt(void);

void connectToMqttBroker(void);

void subscribePartnerData(void);

void updateMqtt(void);

#endif