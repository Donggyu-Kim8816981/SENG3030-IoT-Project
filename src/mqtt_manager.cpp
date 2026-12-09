/*
 * FILE                 : mqtt_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file manages secure Wi-Fi and MQTT communication.
 *     It receives subscribe and unsubscribe commands from the
 *     Control Panel, manages dynamic topic subscriptions, restores
 *     subscriptions after reconnecting, and stores received messages.
 */
#include <M5Unified.h>

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

#include <stdio.h>
#include <string.h>

#include "mqtt_manager.h"
#include "subscription_manager.h"
#include "message_store.h"
#include "secrets.h"

#define MQTT_BROKER \
    "p07da41d.ala.us-east-1.emqxsl.com"

#define MQTT_PORT 8883

#define MQTT_BUFFER_SIZE 1200

#define MQTT_KEEP_ALIVE 60

#define MQTT_RETRY_DELAY 25000

#define TOPIC_LENGTH 160

// Need to change this to the username used by the Control Panel
#define CONTROLLER_USERNAME \
    "YOUR_CONTROLLER_USERNAME"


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


static char subscribeCommandTopic[
    TOPIC_LENGTH
];

static char unsubscribeCommandTopic[
    TOPIC_LENGTH
];


static void buildCommandTopics(void);

static void subscribeCommandTopics(void);

static void restoreSubscriptions(void);

static void mqttCallback(
    char *topic,
    byte *payload,
    unsigned int length
);

static int copyPayloadToText(
    char *destination,
    size_t destinationSize,
    const byte *payload,
    unsigned int length
);

static void handleSubscribeCommand(
    const char *topic
);

static void handleUnsubscribeCommand(
    const char *topic
);

/*
 * FUNCTION            : setupWifi
 * DESCRIPTION         :
 *     Initializes the Wi-Fi connection using the configured network
 *     credentials and waits until the device is connected.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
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

/*
 * FUNCTION            : setupMqtt
 * DESCRIPTION         :
 *     Configures the MQTT client, secure network connection, broker
 *     settings, callback function, and MQTT buffer size.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void setupMqtt(void)
{
    buildCommandTopics();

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

/*
 * FUNCTION            : connectToMqttBroker
 * DESCRIPTION         :
 *     Connects the device to the MQTT broker, subscribes to the
 *     command topics, and restores previously active subscriptions
 *     after a successful connection.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void connectToMqttBroker(void)
{
    uint8_t mac[6];

    char clientId[64];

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

            // Always restore the two Control Panel command topics
            subscribeCommandTopics();

            // Restore data topics that were selected before disconnect
            restoreSubscriptions();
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

/*
 * FUNCTION            : updateMqtt
 * DESCRIPTION         :
 *     Maintains the MQTT connection and processes incoming MQTT
 *     messages. It reconnects to the broker when necessary.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void updateMqtt(void)
{
    if (!client.connected())
    {
        connectToMqttBroker();
    }

    client.loop();
}

/*
 * FUNCTION            : buildCommandTopics
 * DESCRIPTION         :
 *     Builds the subscribe and unsubscribe MQTT command topic strings
 *     using the configured controller and device usernames.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void buildCommandTopics(void)
{
    // Example:
    // controllerUser/deviceUser/subscribe
    snprintf(
        subscribeCommandTopic,
        sizeof(subscribeCommandTopic),
        "%s/%s/subscribe",
        CONTROLLER_USERNAME,
        MQTT_USERNAME
    );

    snprintf(
        unsubscribeCommandTopic,
        sizeof(unsubscribeCommandTopic),
        "%s/%s/unsubscribe",
        CONTROLLER_USERNAME,
        MQTT_USERNAME
    );
}

/*
 * FUNCTION            : subscribeCommandTopics
 * DESCRIPTION         :
 *     Subscribes the MQTT client to the device-specific subscribe
 *     and unsubscribe command topics.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void subscribeCommandTopics(void)
{
    client.subscribe(
        subscribeCommandTopic
    );

    client.subscribe(
        unsubscribeCommandTopic
    );

    Serial.print(
        "Listening for subscribe commands on: "
    );

    Serial.println(
        subscribeCommandTopic
    );

    Serial.print(
        "Listening for unsubscribe commands on: "
    );

    Serial.println(
        unsubscribeCommandTopic
    );
}

/*
 * FUNCTION            : restoreSubscriptions
 * DESCRIPTION         :
 *     Re-subscribes the MQTT client to all topics currently stored
 *     in the subscription manager after reconnecting to the broker.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void restoreSubscriptions(void)
{
    int i;
    int count;
    const char *topic;

    count = getSubscriptionCount();

    for (i = 0; i < count; i++)
    {
        topic = getSubscription(i);

        if (
            topic == NULL ||
            topic[0] == '\0'
        )
        {
            continue;
        }

        if (client.subscribe(topic))
        {
            Serial.print(
                "Restored subscription: "
            );

            Serial.println(
                topic
            );
        }
        else
        {
            Serial.print(
                "Failed to restore subscription: "
            );

            Serial.println(
                topic
            );
        }
    }
}

/*
 * FUNCTION            : mqttCallback
 * DESCRIPTION         :
 *     Processes incoming MQTT messages. Subscribe and unsubscribe
 *     commands are handled separately, while regular data messages
 *     are stored for use by the device display.
 * PARAMETERS          :
 *     char *topic            : MQTT topic on which the message arrived
 *     byte *payload          : received MQTT payload data
 *     unsigned int length    : number of bytes in the payload
 * RETURNS             :
 *     void
 */
static void mqttCallback(
    char *topic,
    byte *payload,
    unsigned int length
)
{
    char message[
        TOPIC_LENGTH
    ];

    unsigned int i;

    if (
        !copyPayloadToText(
            message,
            sizeof(message),
            payload,
            length
        )
    )
    {
        Serial.println(
            "MQTT message too large"
        );

        return;
    }


    if (
        strcmp(
            topic,
            subscribeCommandTopic
        ) == 0
    )
    {
        handleSubscribeCommand(
            message
        );

        return;
    }


    if (
        strcmp(
            topic,
            unsubscribeCommandTopic
        ) == 0
    )
    {
        handleUnsubscribeCommand(
            message
        );

        return;
    }


    // Other messages are data from dynamically subscribed topics.
    storeMessage(
        topic,
        message
    );
    
    Serial.print(
        "Message received on topic: "
    );

    Serial.println(
        topic
    );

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

/*
 * FUNCTION            : handleSubscribeCommand
 * DESCRIPTION         :
 *     Adds a requested MQTT topic to the subscription manager and
 *     subscribes the MQTT client to that topic.
 * PARAMETERS          :
 *     const char *topic : MQTT topic requested by the Control Panel
 * RETURNS             :
 *     void
 */
static void handleSubscribeCommand(
    const char *topic
)
{
    if (
        topic == NULL ||
        topic[0] == '\0'
    )
    {
        return;
    }


    if (
        addSubscription(topic)
    )
    {
        client.subscribe(
            topic
        );

        Serial.print(
            "Subscribed to data topic: "
        );

        Serial.println(
            topic
        );
    }
    else
    {
        Serial.println(
            "Could not add subscription"
        );
    }
}

/*
 * FUNCTION            : handleUnsubscribeCommand
 * DESCRIPTION         :
 *     Unsubscribes the MQTT client from the requested topic and
 *     removes the topic from the subscription manager.
 * PARAMETERS          :
 *     const char *topic : MQTT topic requested for removal
 * RETURNS             :
 *     void
 */
static void handleUnsubscribeCommand(
    const char *topic
)
{
    if (
        topic == NULL ||
        topic[0] == '\0'
    )
    {
        return;
    }


    client.unsubscribe(
        topic
    );


    if (
        removeSubscription(topic)
    )
    {
        Serial.print(
            "Unsubscribed from data topic: "
        );

        Serial.println(
            topic
        );
    }
    else
    {
        Serial.print(
            "Topic was not in subscription list: "
        );

        Serial.println(
            topic
        );
    }
}

/*
 * FUNCTION            : copyPayloadToText
 * DESCRIPTION         :
 *     Copies an MQTT payload into a character buffer and adds a null
 *     terminator so that the payload can be processed as text.
 * PARAMETERS          :
 *     char *destination       : buffer used to store the converted text
 *     size_t destinationSize  : total size of the destination buffer
 *     const byte *payload     : MQTT payload data to copy
 *     unsigned int length     : number of payload bytes received
 * RETURNS             :
 *     int : 1 if the payload was copied successfully, otherwise 0
 */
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


    // Remove CR/LF if the Control Panel sends them.
    while (
        length > 0 &&
        (
            destination[length - 1] == '\r' ||
            destination[length - 1] == '\n'
        )
    )
    {
        destination[length - 1] = '\0';

        length--;
    }


    return 1;
}