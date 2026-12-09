/*
 * FILE          : main.cpp
 * PROJECT       : SENG3030 Project - IoT Prototype
 * PROGRAMMERS   : Ritik Vyas, Che-Ping Chien, Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION : 2026-12-08
 * DESCRIPTION   : Receives the sensor data sent by our data acquisition device
 *                 through the MQTT server and shows it on the screen. The data is
 *                 split into four pages and the front button moves to the next page.
 */
#include "config.h"

// capture the MQTT topic form the partner's username
std::string mqttPartnerUsername = "cchien0616";
const std::string mqttPartnerBase = "SENG3030/Friday/" + mqttPartnerUsername + "/";

// all topics to capture from the partner's device
const std::string mqttPartnerShtTemperature = mqttPartnerBase + "sensor/sht_temperature";
const std::string mqttPartnerHumidity = mqttPartnerBase + "sensor/sht_humidity";
const std::string mqttPartnerQmpTemperature = mqttPartnerBase + "sensor/qmp_temperature";
const std::string mqttPartnerPressure = mqttPartnerBase + "sensor/qmp_pressure";
const std::string mqttPartnerAltitude = mqttPartnerBase + "sensor/qmp_altitude";
const std::string mqttPartnerAccel = mqttPartnerBase + "sensor/imu_accel";
const std::string mqttPartnerGyro = mqttPartnerBase + "sensor/imu_gyro";
const std::string mqttPartnerBattery = mqttPartnerBase + "sensor/battery";
const std::string mqttPartnerStatus = mqttPartnerBase + "status";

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

bool micOn = false;
bool micSending = false;

// true while the speaker is on
bool speakerOn = false;

// state of the incoming clip from another device
bool micReceiving = false;
bool micClipReady = false;
bool micPlaying = false;
size_t micBytesReceived = 0;
unsigned long micLastPieceTime = 0;

// if new data have not arrived for 1000ms play the data that is in the buffer
static constexpr const unsigned long micWaitTime = 1000;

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

// function prototyoe for mic and speaker
void recordMicSlot(void);
void startMicClip(void);
void sendMicPiece(void);

void storeMicPiece(byte *payload, unsigned int length);
void markMicClipReady(void);
void checkMicClip(void);
void playMicClip(void);
void turnOnSpeaker(void);
void turnOnMic(void);
void playReadyBeep(void);

// function prototypes
void setupDisplay(void);
void checkButtons(void);
void subscribePartnerData(void);
void storePartnerValue(char *topic, byte *payload, unsigned int length);
void drawPage(void);
void drawValues(void);
void drawLine(int32_t y, String text);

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

// Function: subscribePartnerData()
// Description: subscribes to every topic from partner's device
// Parameters: none
// Return: none
void subscribePartnerData(void)
{
    client.subscribe((mqttPartnerBase + "#").c_str());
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

// Function: storeMicPiece()
// Description: saves one piece of an incoming clip into the ring buffer,
//              and turns the mic off when the first piece arrives
// Parameters: byte *payload - the piece of audio
//             unsigned int length - how many bytes are in the piece
// Return: none
void storeMicPiece(byte *payload, unsigned int length)
{
    // the last clip is still playing from the ring buffer, so skip this piece
    if (micPlaying)
    {
        return;
    }

    // the piece does not fit in the ring buffer, so skip it
    if (micBytesReceived + length > record_size * sizeof(int16_t))
    {
        return;
    }

    // first piece of a new clip, turn off the mic so it does not overwrite
    if (micBytesReceived == 0)
    {
        M5.Mic.end();
        micOn = false;
        micReceiving = true;
        Serial.println("Receiving audio clip...");
    }

    // copy the piece after the bytes that are already received one byte at a time
    byte *bufferBytes = (byte *)rec_data;
    for (unsigned int i = 0; i < length; i++)
    {
        bufferBytes[micBytesReceived + i] = payload[i];
    }
    micBytesReceived = micBytesReceived + length;
    micLastPieceTime = millis();
}

// Function: markMicClipReady()
// Description: the meta message comes after the last piece, so the clip is complete
// Parameters: none
// Return: none
void markMicClipReady(void)
{
    if (micReceiving)
    {
        micClipReady = true;
    }
}

// Function: checkMicClip()
// Description: runs every loop, turns the mic back on when the speaker is done,
//              and plays an incoming clip once it is complete
// Parameters: none
// Return: none
void checkMicClip(void)
{
    // the speaker has finished and no clip is coming in, so go back to recording
    if (speakerOn && !M5.Speaker.isPlaying() && !micReceiving)
    {
        turnOnMic();
    }

    // the meta message never came, so play what arrived once the pieces stops
    if (micReceiving && millis() - micLastPieceTime >= micWaitTime)
    {
        micClipReady = true;
    }

    if (micClipReady)
    {
        playMicClip();
    }
}

// Function: playMicClip()
// Description: plays the incoming clip from the ring buffer in the background
// Parameters: none
// Return: none
void playMicClip(void)
{
    turnOnSpeaker();

    Serial.print("Playing audio clip, bytes received: ");
    Serial.println(micBytesReceived);

    // two bytes make one sample
    M5.Speaker.playRaw(rec_data, micBytesReceived / sizeof(int16_t), record_samplerate, false, 1, 0);

    micPlaying = true;
    micReceiving = false;
    micClipReady = false;
}

// Function: turnOnSpeaker()
// Description: turns the mic off and the speaker on
// Parameters: none
// Return: none
void turnOnSpeaker(void)
{
    if (speakerOn)
    {
        return;
    }

    // wait for the mic to stop by itself
    M5.Mic.end();
    micOn = false;

    M5.Speaker.begin();
    speakerOn = true;
}

// Function: turnOnMic()
// Description: turns the speaker off and the mic back on
// Parameters: none
// Return: none
void turnOnMic(void)
{
    M5.Speaker.end();
    speakerOn = false;

    // a clip from someone else just played and clear it
    if (micPlaying)
    {
        memset(rec_data, 0, record_size * sizeof(int16_t));
        micBytesReceived = 0;
        micPlaying = false;
    }

    M5.Mic.begin();
    micOn = true;
}

// Function: playReadyBeep()
// Description: beeps to show the device is ready for a new message,
//              the GUI calls this after the device is shaken
// Parameters: none
// Return: none
void playReadyBeep(void)
{
    turnOnSpeaker();

    // made a little longer so it is easy to hear
    M5.Speaker.tone(4000, 100);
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
    // audio can be received from any device
    String topicText = topic;
    if (topicText.endsWith("mic/bytes")){
        storeMicPiece(payload,length);
        return;
    }
    if (topicText.endsWith("mic/meta")){
        markMicClipReady();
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