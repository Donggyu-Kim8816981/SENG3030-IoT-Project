/*
 * FILE          : main.cpp
 * PROJECT       : SENG3030 Assignment 4 - Data Display Device
 * PROGRAMMERS   : Ritik Vyas, Che-Ping Chien
 * FIRST VERSION : 2026-11-09
 * DESCRIPTION   : Receives the sensor data sent by our data acquisition device
 *                 through the MQTT server and shows it on the screen. The data is
 *                 split into four pages and the front button moves to the next page.
 */

#include "M5Unified.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <string.h>

// constants for WiFi and MQTT
const char* ssid = "Cloudwifi-327-B";         // Wifi name
const char* password = "";                    // Wifi Password
std::string mqtt_username = "rvyas9611";      // MQTT Username
std::string mqtt_password = "9611";           // MQTT Password
const char *mqtt_broker = "p07da41d.ala.us-east-1.emqxsl.com";  // MQTT server address

const int mqtt_port = 8883; // MQTT server port

const std::string mqtt_base = "SENG3030/Friday/" + mqtt_username + "/";
WiFiClientSecure espClient;
PubSubClient client(espClient);

// constant to hold TLS certificate for MQTT server
const char* ca_cert = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD
QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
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

// username of the control panel whose commands this device obeys.
// The panel sends the topic to (un)subscribe as the message on
// SENG3030/Friday/<controller>/<this device>/subscribe or .../unsubscribe
std::string mqttControllerUsername = "cchien0616";
const std::string mqttControlBase = "SENG3030/Friday/" + mqttControllerUsername + "/" + mqtt_username + "/";
const std::string mqttControlSubscribe = mqttControlBase + "subscribe";
const std::string mqttControlUnsubscribe = mqttControlBase + "unsubscribe";

// this device reports its current subscriptions here (retained, one topic per line)
// so the control panel can show what the device is really subscribed to
const std::string mqttSubscriptionsReport = mqtt_base + "subscriptions";

// data topics the control panel told us to subscribe to; kept in RAM only,
// so the device starts with no subscriptions after every power up
const int maxSubscriptions = 10;
String activeSubscriptions[maxSubscriptions];
int activeSubscriptionCount = 0;

// capture the MQTT topic form the partner's username
// NOTE: these partner topics are no longer subscribed to directly - the device starts with
// no data subscriptions and the control panel decides what to subscribe to. They are only
// used to decide which display page a received value belongs on (to be replaced by the
// topic-driven Device GUI).
std::string mqttPartnerUsername = "cchien0616";
const std::string mqttPartnerBase = "SENG3030/Friday/" + mqttPartnerUsername + "/";

// all topics to capture from the partner's device
const std::string mqttPartnerShtTemperature = mqttPartnerBase + "sht_temperature";
const std::string mqttPartnerHumidity = mqttPartnerBase + "humidity";
const std::string mqttPartnerQmpTemperature = mqttPartnerBase + "qmp_temperature";
const std::string mqttPartnerPressure = mqttPartnerBase + "pressure";
const std::string mqttPartnerAltitude = mqttPartnerBase + "altitude";
const std::string mqttPartnerAccel = mqttPartnerBase + "accel";
const std::string mqttPartnerGyro = mqttPartnerBase + "gyro";
const std::string mqttPartnerBattery = mqttPartnerBase + "battery";
const std::string mqttPartnerStatus = mqttPartnerBase + "status";
const std::string mqttPartnerAudio = mqttPartnerBase + "audio";

// variables to hold the sensor values received from the partner's device through MQTT server
String shtTemperatureValue = "--";
String humidityValue = "--";
String qmpTemperatureValue = "--";
String pressureValue = "--";
String altitudeValue = "--";
String accelValue = "--";
String gyroValue = "--";
String batteryValue = "--";
String statusValue = "--";

// constants to capture the audio clip
static constexpr const size_t audioSampleCount = 100 * 480;
static constexpr const size_t audioSampleRate = 44100;
static int16_t *audioData;
size_t audioBytesReceived = 0;
bool audioReady = false;

// current page and total pages to display the sensor values received from the partner's device
const int pageCount = 4;
int currentPage = 0;

// true when the whole page needs to be drawn again
bool pageChanged = true;
// true when new data came in and only the values need to be displayed
bool valuesChanged = false;

// position of the title and each data line on the screen
const int32_t titleY = 15;
const int32_t line1Y = 45;
const int32_t line2Y = 70;
const int32_t line3Y = 95;
const int32_t line4Y = 120;

// function prototypes
void setupDisplay(void);
void checkButtons(void);
void restoreSubscriptions(void);
void handleControlMessage(bool isSubscribe, byte *payload, unsigned int length);
int findSubscription(String topic);
void addSubscription(String topic);
void removeSubscription(String topic);
void publishSubscriptionList(void);
void storePartnerValue(char *topic, byte *payload, unsigned int length);
void drawPage(void);
void drawValues(void);
void drawLine(int32_t y, String text);
void storePartnerAudio(byte *payload, unsigned int length);
void playPartnerAudio(void);

// function prototypes for wifi and mqtt
void setup_wifi(void);
void connectToMQTTBroker(void);
void mqttCallback(char *topic, byte *payload, unsigned int length);

// Function: setup()
// Description: runs once at start up, sets up the screen, connects to wifi
//              and the mqtt server, then starts listening topartner's topics
// Parameters: none
// Return: none
void setup()
{
    auto cfg = M5.config();
    M5.begin(cfg);

    Serial.begin(115200);
    Serial.println("***** Starting Setup *****");

    // set up the screen and show that we are still connecting
    setupDisplay();
    drawLine(line2Y, "connecting");

    // set aside memory for my partner's audio clip
    audioData = (typeof(audioData))heap_caps_malloc(audioSampleCount * sizeof(int16_t), MALLOC_CAP_8BIT);
    memset(audioData, 0, audioSampleCount * sizeof(int16_t));

    M5.Speaker.setVolume(255);  // put speaker on maximum volume
    M5.Speaker.begin();

    // connect to wifi and mqtt server
    setup_wifi();

    // Set Root CA certificate
    espClient.setCACert(ca_cert);

    client.setServer(mqtt_broker, mqtt_port);
    client.setKeepAlive(60);
    client.setCallback(mqttCallback);
    client.setBufferSize(1200);
    connectToMQTTBroker();

    // start listening for commands from the control panel
    restoreSubscriptions();
}

// Function: loop()
// Description: runs over and over, checks the button, keeps the mqtt connection
//              alive and redraws the screen when the page or the data changes
// Parameters: none
// Return: none
void loop()
{
    // go to the next page when button A is pressed
    checkButtons();

    // reconnect if the connection is lost and listen again
    if (!client.connected()) {
        connectToMQTTBroker();
        restoreSubscriptions();
    }
    // Required for subscriptions to fire callback
    client.loop();

    // play audio clip once all of the chunk has arrived
    if (audioReady)
    {
        playPartnerAudio();
    }

    // draw new page or new values when changed
    if (pageChanged)
    {
        drawPage();
        pageChanged = false;
        valuesChanged = false;
    }
    else if (valuesChanged)
    {
        drawValues();
        valuesChanged = false;
    }
}

// Function: setupDisplay()
// Description: sets up the screen using the display settings
// Parameters: none
// Return: none
void setupDisplay(void)
{
    M5.Display.setRotation(1);
    M5.Display.setTextColor(GREEN);
    M5.Display.setTextDatum(middle_center);
    M5.Display.setFont(&fonts::FreeSansBold9pt7b);
    M5.Display.setTextSize(1);
    M5.Display.clear();
}

// Function: checkButtons()
// Description: moves to the next page when the button A is pressed,
//              after the last page it goes back to the first one
// Parameters: none
// Return: none
void checkButtons(void)
{
    M5.update(); // fetch the button state

    if (M5.BtnA.wasPressed())
    {
        currentPage++;
        if (currentPage >= pageCount)
        {
            currentPage = 0;
        }
        pageChanged = true;
    }
}

// Function: restoreSubscriptions()
// Description: subscribes to the control panel's subscribe / unsubscribe topics
//              for this device. Called at start up and after every reconnect,
//              because the broker forgets subscriptions when the connection drops.
//              Also re-subscribes to every data topic the control panel asked for
//              (none right after power up) and reports the list to the panel.
// Parameters: none
// Return: none
void restoreSubscriptions(void)
{
    client.subscribe(mqttControlSubscribe.c_str());
    client.subscribe(mqttControlUnsubscribe.c_str());

    Serial.print("Listening for control messages on ");
    Serial.println(mqttControlBase.c_str());

    for (int i = 0; i < activeSubscriptionCount; i++)
    {
        client.subscribe(activeSubscriptions[i].c_str());
    }

    publishSubscriptionList();
}

// Function: handleControlMessage()
// Description: runs a subscribe or unsubscribe command from the control panel.
//              The message itself is the topic to (un)subscribe.
// Parameters: bool isSubscribe - true for subscribe, false for unsubscribe
//             byte *payload - the message (topic text, not null terminated)
//             unsigned int length - how many bytes are in the message
// Return: none
void handleControlMessage(bool isSubscribe, byte *payload, unsigned int length)
{
    // copy the topic out first: PubSubClient reuses the same buffer for
    // anything we send, so payload is not valid after subscribe / publish
    String topic = "";
    for (unsigned int i = 0; i < length; i++)
    {
        topic = topic + (char) payload[i];
    }
    topic.trim();

    if (topic.length() == 0)
    {
        Serial.println("Control message ignored: empty topic");
        return;
    }

    if (isSubscribe)
    {
        addSubscription(topic);
    }
    else
    {
        removeSubscription(topic);
    }
}

// Function: findSubscription()
// Description: looks for a topic in the list of active subscriptions
// Parameters: String topic - the topic to look for
// Return: int - its position in the list, or -1 if it is not there
int findSubscription(String topic)
{
    for (int i = 0; i < activeSubscriptionCount; i++)
    {
        if (activeSubscriptions[i] == topic)
        {
            return i;
        }
    }
    return -1;
}

// Function: addSubscription()
// Description: subscribes to a data topic and adds it to the active list,
//              unless it is already there or the list is full
// Parameters: String topic - the topic to subscribe to
// Return: none
void addSubscription(String topic)
{
    if (findSubscription(topic) >= 0)
    {
        Serial.print("Already subscribed to ");
        Serial.println(topic);
        publishSubscriptionList();
        return;
    }
    if (activeSubscriptionCount >= maxSubscriptions)
    {
        Serial.print("Subscription list full, ignored ");
        Serial.println(topic);
        return;
    }

    if (client.subscribe(topic.c_str()))
    {
        activeSubscriptions[activeSubscriptionCount] = topic;
        activeSubscriptionCount++;
        Serial.print("Subscribed to ");
        Serial.println(topic);
        publishSubscriptionList();
    }
    else
    {
        Serial.print("Subscribe failed for ");
        Serial.println(topic);
    }
}

// Function: removeSubscription()
// Description: unsubscribes from a data topic and removes it from the active list
// Parameters: String topic - the topic to unsubscribe from
// Return: none
void removeSubscription(String topic)
{
    int index = findSubscription(topic);
    if (index < 0)
    {
        Serial.print("Not subscribed to ");
        Serial.println(topic);
        publishSubscriptionList();
        return;
    }

    client.unsubscribe(topic.c_str());

    // close the gap in the list
    for (int i = index; i < activeSubscriptionCount - 1; i++)
    {
        activeSubscriptions[i] = activeSubscriptions[i + 1];
    }
    activeSubscriptionCount--;
    activeSubscriptions[activeSubscriptionCount] = "";

    Serial.print("Unsubscribed from ");
    Serial.println(topic);
    publishSubscriptionList();
}

// Function: publishSubscriptionList()
// Description: sends the active subscriptions, one per line, as a retained
//              message so the control panel always sees the latest list.
//              An empty list sends an empty message.
// Parameters: none
// Return: none
void publishSubscriptionList(void)
{
    String report = "";
    for (int i = 0; i < activeSubscriptionCount; i++)
    {
        if (i > 0)
        {
            report = report + "\n";
        }
        report = report + activeSubscriptions[i];
    }

    client.publish(mqttSubscriptionsReport.c_str(), (const uint8_t *)report.c_str(), report.length(), true);
}

// Function: storePartnerValue()
// Description: turns the message into text and saves it into the right variable
//              depending on which topic it came from
// Parameters: char *topic - the topic the message came in on
//             byte *payload - the message itself
//             unsigned int length - how many bytes are in the message
// Return: none
void storePartnerValue(char *topic, byte *payload, unsigned int length)
{
    // turn the message into text and one character at a time
    String text = "";
    for (unsigned int i = 0; i < length; i++)
    {
        text = text + (char) payload[i];
    }

    if (mqttPartnerShtTemperature == topic)
    {
        shtTemperatureValue = text;
    }
    else if (mqttPartnerHumidity == topic)
    {
        humidityValue = text;
    }
    else if (mqttPartnerQmpTemperature == topic)
    {
        qmpTemperatureValue = text;
    }
    else if (mqttPartnerPressure == topic)
    {
        pressureValue = text;
    }
    else if (mqttPartnerAltitude == topic)
    {
        altitudeValue = text;
    }
    else if (mqttPartnerAccel == topic)
    {
        accelValue = text;
    }
    else if (mqttPartnerGyro == topic)
    {
        gyroValue = text;
    }
    else if (mqttPartnerBattery == topic)
    {
        batteryValue = text;
    }
    else if (mqttPartnerStatus == topic)
    {
        statusValue = text;
    }
    else
    {
        return;
    }

    valuesChanged = true;
}

// Function: drawPage()
// Description: clears the screen and draws the title and values for the current page
// Parameters: none
// Return: none
void drawPage(void)
{
    M5.Display.clear();
    M5.Display.setTextColor(GREEN);

    if (currentPage == 0)
    {
        M5.Display.drawString("SHT30 Sensor  1/4", 120, titleY);
    }
    else if (currentPage == 1)
    {
        M5.Display.drawString("QMP6988 Sensor  2/4", 120, titleY);
    }
    else if (currentPage == 2)
    {
        M5.Display.drawString("Motion Sensor  3/4", 120, titleY);
    }
    else
    {
        M5.Display.drawString("Device  4/4", 120, titleY);
    }

    drawValues();
}

// Function: drawValues()
// Description: draws only the values of the current page,
//              so the title does not flicker when new data comes in
// Parameters: none
// Return: none
void drawValues(void)
{
    M5.Display.setTextColor(WHITE);

    if (currentPage == 0)
    {
        drawLine(line1Y, "Temperature: " + shtTemperatureValue);
        drawLine(line2Y, "Humidity: " + humidityValue);
    }
    else if (currentPage == 1)
    {
        drawLine(line1Y, "Temperature: " + qmpTemperatureValue);
        drawLine(line2Y, "Pressure: " + pressureValue);
        drawLine(line3Y, "Altitude: " + altitudeValue);
    }
    else if (currentPage == 2)
    {
        drawLine(line1Y, "Accelerometer");
        drawLine(line2Y, accelValue);
        drawLine(line3Y, "Gyroscope");
        drawLine(line4Y, gyroValue);
    }
    else
    {
        drawLine(line1Y, "Battery: " + batteryValue);
        drawLine(line2Y, "Status: " + statusValue);
    }
}

// Function: drawLine()
// Description: covers the old text on one line with black,
//              then writes the new text in the middle of the screen
// Parameters: int32_t y - how far down the screen the line is
//             String text - the text to show on that line
// Return: none
void drawLine(int32_t y, String text)
{
    M5.Display.fillRect(0, y - 12, M5.Display.width(), 24, TFT_BLACK);
    M5.Display.drawString(text, 120, y);
}

// Function: storePartnerAudio()
// Description: copies one piece of my partner's audio clip into the audio memory,
//              and marks the clip ready once all 100 pieces have arrived
// Parameters: byte *payload - the piece of audio
//             unsigned int length - how many bytes are in the piece
// Return: none
void storePartnerAudio(byte *payload, unsigned int length)
{
    // if the chunk is too big to fit in memory then ignore it
    if (audioBytesReceived + length > audioSampleCount * sizeof(int16_t))
    {
        return;
    }

    // copy the chunk into the audio memory one byte at a time
    byte *audioBytes = (byte *)audioData;
    for (unsigned int i = 0; i < length; i++)
    {
        audioBytes[audioBytesReceived + i] = payload[i];
    }
    audioBytesReceived = audioBytesReceived + length;

    // once every chunk has arrived, mark the clip as ready so loop() plays it
    if (audioBytesReceived >= audioSampleCount * sizeof(int16_t))
    {
        audioReady = true;
    }
}

// Function: playPartnerAudio()
// Description: plays the audio clip from my partner through the speaker,
//              then gets ready for the next clip
// Parameters: none
// Return: none
void playPartnerAudio(void)
{
    Serial.println("Playing audio clip");

    // speaker plays it in the background
    M5.Speaker.playRaw(audioData, audioBytesReceived / sizeof(int16_t), audioSampleRate, false, 1, 0);

    // get ready for the next clip
    audioBytesReceived = 0;
    audioReady = false;
}

// Function: setup_wifi()
// Description: connects to the wifi network
// Parameters: none
// Return: none
void setup_wifi() {
    delay(10);
    // start by connecting to a WiFi network
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("");
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
}

// Function: connectToMQTTBroker()
// Description: connects to the mqtt server and keeps trying until it works
// Parameters: none
// Return: none
void connectToMQTTBroker() {
    while (!client.connected()) {
        String client_id = "esp32-client-" + String(WiFi.macAddress());
        Serial.printf("Connecting to MQTT Broker as %s.....\n", client_id.c_str());
        if (client.connect(client_id.c_str(), mqtt_username.c_str(), mqtt_password.c_str())) {
            Serial.println("Connected to MQTT broker");
            // Publish message upon successful connection
            client.publish((mqtt_base + "hello").c_str(), "Hello SENG3030!");
        } else {
            Serial.print("Failed to connect to MQTT broker, rc=");
            Serial.print(client.state());
            Serial.println(" try again in 5 seconds");
            delay(25000);
        }
    }
}

// Function: mqttCallback()
// Description: runs every time a message comes in, saves my partner's values
//              and prints the message to the monitor
// Parameters: char *topic - the topic the message came in on
//             byte *payload - the message itself
//             unsigned int length - how many bytes are in the message
// Return: none
void mqttCallback(char *topic, byte *payload, unsigned int length)
{
    // the message is a command from the control panel
    if (mqttControlSubscribe == topic || mqttControlUnsubscribe == topic) {
        Serial.print("Control message received on topic: ");
        Serial.println(topic);
        handleControlMessage(mqttControlSubscribe == topic, payload, length);
        return;
    }

    // the message is piece of audio clip
    if (mqttPartnerAudio == topic) {
        storePartnerAudio(payload, length);
        return;
    }

    // sensor data only comes back after the whole clip was sent
    if (audioBytesReceived > 0) {
        audioReady = true;
    }

    // save the value if it came from one of topics
    storePartnerValue(topic, payload, length);

    Serial.print("Message received on topic: ");
    Serial.println(topic);
    Serial.print("Message:");
    
    for (unsigned int i = 0; i < length; i++) {
        Serial.print((char) payload[i]);
    }
    Serial.println();
    Serial.println("-----------------------");
}