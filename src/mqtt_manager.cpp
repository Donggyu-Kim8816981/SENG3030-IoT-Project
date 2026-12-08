#include <M5Unified.h>

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

#include <stdio.h>
#include <string.h>

#include "mqtt_manager.h"
#include "sensor_data.h"
#include "display_manager.h"
#include "audio_manager.h"
#include "secrets.h"

#define MQTT_BROKER \
    "p07da41d.ala.us-east-1.emqxsl.com"

#define MQTT_PORT 8883

#define MQTT_TOPIC_ROOT \
    "SENG3030/Friday"

#define PARTNER_USERNAME \
    "cchien0616"

#define MQTT_BUFFER_SIZE 1200

#define MQTT_KEEP_ALIVE 60

#define MQTT_RETRY_DELAY 25000

#define TOPIC_LENGTH 160

#define PAYLOAD_TEXT_LENGTH 128


static const char *caCert = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD
QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpY2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IENBMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEA4jvhEXLeqKTTo1eqUKKPC3eQyaKl7hLOllsB
CSDMAZOnTjC3U/dDxGkAV53ijSLdhwZAAIEJzs4bg7/fzTtxRuLWZscFs3YnFo97
nh6Vfe63SKMI2tavegw5BmV/Sl0fvBf4q77uKNd0f3p4mVmFaG5cIzJLv07A6Fpt
43C/dxC//AH2hdmoRBBYMql1GNXRor5H4idq9Joz+EkIYIvUX7Q6hL+hqkpMfT7P
T19sdl6gSzeRntwi5m3OFBqOasv+zbMUZBfHWymeMr/y7vrTC0LUq7dBMtoM1O/4
gdW7jVg/tRvoSSiicNoxBN33shbyTApOB6jtSj1etX+jkMOvJwIDAQABo2MwYTAO
BgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4EFgQUA95QNVbR
TLtm8KPiGxvDl7I90VUwHwYDVR0jBBgwFoAUA95QNVbRTLtm8KPiGxvDl7I90VUw
DQYJKoZIhvcNAQEFBQADggEBAMucN6pIExIK+t1EnE9SsPTfrgT1eXkIoyQY/Esr
hMAtudXH/vTBH1jLuG2cenTnmCmrEbXjcKChzUyImZOMkXDiqw8cvpOp/2PV5Adg
06O/nVsJ8dWO41P0jmP6P6fbtGbfYmbW0W5BjfIttep3Sp+dWOIrWcBAI+0tKIJF
PnlUkiaY4IBIqDfv8NZ5YBberOgOzW6sRBc4L0na4UU+Krk2U886UAb3LujEV0ls
YSEY1QSteDwsOoBrp+uvFRTp2InBuThs4pFsiv9kuXclVzDAGySj4dzp30d8tbQk
CAUw7C29C79Fv1C5qfPrmAESrciIxpg0X40KPMbp1ZWVbd4=
-----END CERTIFICATE-----
)EOF";


static WiFiClientSecure wifiClient;

static PubSubClient client(
    wifiClient
);


static char localBaseTopic[
    TOPIC_LENGTH
];

static char localSubscribeTopic[
    TOPIC_LENGTH
];

static char partnerBaseTopic[
    TOPIC_LENGTH
];

static char partnerSubscribeTopic[
    TOPIC_LENGTH
];

static char partnerShtTemperature[
    TOPIC_LENGTH
];

static char partnerHumidity[
    TOPIC_LENGTH
];

static char partnerQmpTemperature[
    TOPIC_LENGTH
];

static char partnerPressure[
    TOPIC_LENGTH
];

static char partnerAltitude[
    TOPIC_LENGTH
];

static char partnerAccel[
    TOPIC_LENGTH
];

static char partnerGyro[
    TOPIC_LENGTH
];

static char partnerBattery[
    TOPIC_LENGTH
];

static char partnerStatus[
    TOPIC_LENGTH
];

static char partnerAudio[
    TOPIC_LENGTH
];


static void buildTopics(void);

static void mqttCallback(
    char *topic,
    byte *payload,
    unsigned int length
);

static void storePartnerValue(
    const char *topic,
    const byte *payload,
    unsigned int length
);

static int copyPayloadToText(
    char *destination,
    size_t destinationSize,
    const byte *payload,
    unsigned int length
);

static void copyText(
    char *destination,
    size_t destinationSize,
    const char *source
);


void setupWifi(void)
{
    delay(10);

    Serial.println();

    Serial.print(
        "Connecting to "
    );

    Serial.println(
        WIFI_SSID
    );

    WiFi.begin(
        WIFI_SSID,
        WIFI_PASSWORD
    );

    while (
        WiFi.status() !=
        WL_CONNECTED
    )
    {
        delay(500);

        Serial.print(".");
    }

    Serial.println();

    Serial.println(
        "WiFi connected"
    );

    Serial.print(
        "IP address: "
    );

    Serial.println(
        WiFi.localIP()
    );
}


void setupMqtt(void)
{
    buildTopics();

    wifiClient.setCACert(
        caCert
    );

    client.setServer(
        MQTT_BROKER,
        MQTT_PORT
    );

    client.setKeepAlive(
        MQTT_KEEP_ALIVE
    );

    client.setCallback(
        mqttCallback
    );

    client.setBufferSize(
        MQTT_BUFFER_SIZE
    );
}


void connectToMqttBroker(void)
{
    uint8_t mac[6];

    char clientId[64];

    char helloTopic[
        TOPIC_LENGTH
    ];

    WiFi.macAddress(mac);

    snprintf(
        clientId,
        sizeof(clientId),
        "esp32-client-%02X%02X%02X%02X%02X%02X",
        mac[0],
        mac[1],
        mac[2],
        mac[3],
        mac[4],
        mac[5]
    );

    while (!client.connected())
    {
        Serial.print(
            "Connecting to MQTT Broker as "
        );

        Serial.println(
            clientId
        );

        if (
            client.connect(
                clientId,
                MQTT_USERNAME,
                MQTT_PASSWORD
            )
        )
        {
            Serial.println(
                "Connected to MQTT broker"
            );

            // Keep original A4 behaviour
            client.subscribe(
                localSubscribeTopic
            );

            snprintf(
                helloTopic,
                sizeof(helloTopic),
                "%shello",
                localBaseTopic
            );

            client.publish(
                helloTopic,
                "Hello SENG3030!"
            );
        }
        else
        {
            Serial.print(
                "Failed to connect, rc="
            );

            Serial.println(
                client.state()
            );

            delay(
                MQTT_RETRY_DELAY
            );
        }
    }
}


void subscribePartnerData(void)
{
    client.subscribe(
        partnerSubscribeTopic
    );

    Serial.print(
        "Subscribed to: "
    );

    Serial.println(
        partnerSubscribeTopic
    );
}


void updateMqtt(void)
{
    if (!client.connected())
    {
        connectToMqttBroker();

        subscribePartnerData();
    }

    client.loop();
}


static void buildTopics(void)
{
    snprintf(
        localBaseTopic,
        sizeof(localBaseTopic),
        "%s/%s/",
        MQTT_TOPIC_ROOT,
        MQTT_USERNAME
    );

    snprintf(
        localSubscribeTopic,
        sizeof(localSubscribeTopic),
        "%s#",
        localBaseTopic
    );

    snprintf(
        partnerBaseTopic,
        sizeof(partnerBaseTopic),
        "%s/%s/",
        MQTT_TOPIC_ROOT,
        PARTNER_USERNAME
    );

    snprintf(
        partnerSubscribeTopic,
        sizeof(partnerSubscribeTopic),
        "%s#",
        partnerBaseTopic
    );

    snprintf(
        partnerShtTemperature,
        sizeof(partnerShtTemperature),
        "%ssht_temperature",
        partnerBaseTopic
    );

    snprintf(
        partnerHumidity,
        sizeof(partnerHumidity),
        "%shumidity",
        partnerBaseTopic
    );

    snprintf(
        partnerQmpTemperature,
        sizeof(partnerQmpTemperature),
        "%sqmp_temperature",
        partnerBaseTopic
    );

    snprintf(
        partnerPressure,
        sizeof(partnerPressure),
        "%spressure",
        partnerBaseTopic
    );

    snprintf(
        partnerAltitude,
        sizeof(partnerAltitude),
        "%saltitude",
        partnerBaseTopic
    );

    snprintf(
        partnerAccel,
        sizeof(partnerAccel),
        "%saccel",
        partnerBaseTopic
    );

    snprintf(
        partnerGyro,
        sizeof(partnerGyro),
        "%sgyro",
        partnerBaseTopic
    );

    snprintf(
        partnerBattery,
        sizeof(partnerBattery),
        "%sbattery",
        partnerBaseTopic
    );

    snprintf(
        partnerStatus,
        sizeof(partnerStatus),
        "%sstatus",
        partnerBaseTopic
    );

    snprintf(
        partnerAudio,
        sizeof(partnerAudio),
        "%saudio",
        partnerBaseTopic
    );
}


static void mqttCallback(
    char *topic,
    byte *payload,
    unsigned int length
)
{
    unsigned int i;

    if (
        strcmp(
            topic,
            partnerAudio
        ) == 0
    )
    {
        storePartnerAudio(
            payload,
            length
        );

        return;
    }

    // Sensor data arriving after audio means the clip is complete
    if (hasPartialAudio())
    {
        markAudioReady();
    }

    storePartnerValue(
        topic,
        payload,
        length
    );

    Serial.print(
        "Message received on topic: "
    );

    Serial.println(topic);

    Serial.print(
        "Message: "
    );

    for (
        i = 0;
        i < length;
        i++
    )
    {
        Serial.print(
            (char)payload[i]
        );
    }

    Serial.println();

    Serial.println(
        "-----------------------"
    );
}


static void storePartnerValue(
    const char *topic,
    const byte *payload,
    unsigned int length
)
{
    char text[
        PAYLOAD_TEXT_LENGTH
    ];

    if (
        !copyPayloadToText(
            text,
            sizeof(text),
            payload,
            length
        )
    )
    {
        return;
    }

    if (
        strcmp(
            topic,
            partnerShtTemperature
        ) == 0
    )
    {
        copyText(
            sensorData.shtTemperature,
            sizeof(sensorData.shtTemperature),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerHumidity
        ) == 0
    )
    {
        copyText(
            sensorData.humidity,
            sizeof(sensorData.humidity),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerQmpTemperature
        ) == 0
    )
    {
        copyText(
            sensorData.qmpTemperature,
            sizeof(sensorData.qmpTemperature),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerPressure
        ) == 0
    )
    {
        copyText(
            sensorData.pressure,
            sizeof(sensorData.pressure),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerAltitude
        ) == 0
    )
    {
        copyText(
            sensorData.altitude,
            sizeof(sensorData.altitude),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerAccel
        ) == 0
    )
    {
        copyText(
            sensorData.accel,
            sizeof(sensorData.accel),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerGyro
        ) == 0
    )
    {
        copyText(
            sensorData.gyro,
            sizeof(sensorData.gyro),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerBattery
        ) == 0
    )
    {
        copyText(
            sensorData.battery,
            sizeof(sensorData.battery),
            text
        );
    }

    else if (
        strcmp(
            topic,
            partnerStatus
        ) == 0
    )
    {
        copyText(
            sensorData.status,
            sizeof(sensorData.status),
            text
        );
    }

    else
    {
        return;
    }

    markValuesChanged();
}


static int copyPayloadToText(
    char *destination,
    size_t destinationSize,
    const byte *payload,
    unsigned int length
)
{
    if (
        destination == NULL ||
        payload == NULL ||
        destinationSize == 0
    )
    {
        return 0;
    }

    if (
        length >=
        destinationSize
    )
    {
        return 0;
    }

    memcpy(
        destination,
        payload,
        length
    );

    destination[length] = '\0';

    return 1;
}


static void copyText(
    char *destination,
    size_t destinationSize,
    const char *source
)
{
    if (
        destination == NULL ||
        source == NULL ||
        destinationSize == 0
    )
    {
        return;
    }

    strncpy(
        destination,
        source,
        destinationSize - 1
    );

    destination[
        destinationSize - 1
    ] = '\0';
}