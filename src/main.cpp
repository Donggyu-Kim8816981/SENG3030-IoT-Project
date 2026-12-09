/*
 * FILE          : main.cpp
 * PROJECT       : SENG3030 Project - IoT Prototype
 * PROGRAMMERS   : Che-Ping Chien, Ritik Vyas, Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION : 2026-12-08
 * Description: This file is the present as a data acquisition device, sending the data of Env Sensor,
 * bettery voltage,Imu XYZ value and recording raw bytes value to mqtt server.
 */
#include "config.h"

// I2C Pins for the external I2C port
#define EXT_SDA 32
#define EXT_SCL 33

//-------Project variable---------------------------------
unsigned long lastReconnectTime = 0;
unsigned long lastwifiTime = 0;
//-------------------------------------------------------
//--------------the Mqtt variable setting------------------
const char *ssid = "Ping’s iPhone ";
const char *password = "1234567891";
std::string mqtt_username = "cchien0616";
std::string mqtt_password = "0616";
const char *mqtt_broker = "p07da41d.ala.us-east-1.emqxsl.com";
const int mqtt_port = 8883;
const std::string mqtt_base = "SENG3030/Friday/" + mqtt_username + "/";
const std::string mqtt_battery = mqtt_base + "sensor/battery";
const std::string mqtt_qmp_temperature = mqtt_base + "sensor/qmp_temperature";
const std::string mqtt_qmp_pressure = mqtt_base + "sensor/qmp_pressure";
const std::string mqtt_qmp_altitude = mqtt_base + "sensor/qmp_altitude";
const std::string mqtt_sht_temperature = mqtt_base + "sensor/sht_temperature";
const std::string mqtt_sht_humidity = mqtt_base + "sensor/sht_humidity";
const std::string mqtt_imu_accel = mqtt_base + "sensor/imu_accel";
const std::string mqtt_imu_gyro = mqtt_base + "sensor/imu_gyro";
const std::string mqtt_mic_meta  = mqtt_base + "mic/meta";

// Certification
const char *ca_cert = R"EOF(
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

WiFiClientSecure espClient;
PubSubClient client(espClient);

//------------------------------------------------
//------------------Mqtt setup function-----------------
void setup_wifi()
{
  // We start by connecting to a WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  unsigned long lastMarkTime = millis();
  while (WiFi.status() != WL_CONNECTED)
  {
    if(millis() - lastMarkTime >= 500)
    {
      lastMarkTime = millis();
      Serial.print(".");
    }
  }
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

// Function: connectToMQTTBroker()
// Description: connecting to mqtt broker(server)
// Paramaters: none
// Return: none
void connectToMQTTBroker()
{
  String client_id = "esp32-client-" + String(WiFi.macAddress());
  Serial.printf("Connecting to MQTT Broker as %s.....\n", client_id.c_str());
  if (client.connect(client_id.c_str(), mqtt_username.c_str(), mqtt_password.c_str()))
  {
    Serial.println("Connected to MQTT broker");
    // client.subscribe((mqtt_base + "#").c_str());
    // Publish message upon successful connection
    client.publish((mqtt_base + "status").c_str(), "online");
  }
  else
  {
    Serial.print("Failed to connect to MQTT broker, rc=");
    Serial.print(client.state());
    Serial.println(" try again in 5 seconds");
  }
}

// main setup
void setup()
{
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  Serial.println("** Starting Setup **");

  setup_wifi();

  audioSetup();

  setup_unit_env();

  updateStatusScreen();

  // Set Root CA certificate
  espClient.setCACert(ca_cert);
  client.setServer(mqtt_broker, mqtt_port);
  client.setKeepAlive(60);
  client.setCallback(mqttCallback); 
  // the default size is 256 bytes
  client.setBufferSize(mqttBufferSize);
}

// Function: loop()
// Description: the core loop workflow,
// how data is contnuously sending to mqtt server, pause 5 sec for sending env and imu data when audio transfer happend,
// avoid network traffic.
// Using millis() as tick counter handle time management for repeat rate
// Paramaters: none
// Return: none
void loop(void)
{

  if (not env_ok)
  {
    // Send error message every 2 sec
    if(millis() - lastEnvMessage >= 2000){
      lastEnvMessage = millis();
      Serial.println("**** Unit ENV not set up ****");
    }
    return;
  }

  // Try to reconnect Mqtt server every 5 sec
  if (!client.connected())
  {
    if (millis() - lastReconnectTime >= 5000)
    {
      lastReconnectTime = millis();
      connectToMQTTBroker();
      subscribePartnerData();
    }
    return;
  }
  client.loop();

  M5.update();
  powerButtonClick();

  if (M5.BtnB.wasClicked())
  {
    playReadyBeep();
  }
  if (is_recording == true)
  {
    recordAudio();
  }
  // Paused five sec when audio sending
  if (M5.BtnA.wasClicked())
  {
    if (micReceiving || micPlaying){
      Serial.println("Busy with incoming clip");
    }
    else
    {
      is_recording = false;
      Serial.println("Uploading audio=======================================================================");
      publishAudio();
      is_recording = true;
      lastAudioTime = millis();
      Serial.println("Uploaded audio========================================================================");
    }

  }

  checkMicClip(); 

  if(is_sending)
  {
    if (millis() - lastAudioTime >= Audio_pause)
    {
      publishENVIMU();
    }
  }

  
}
