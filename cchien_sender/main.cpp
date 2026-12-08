/*
 * File: main.cpp - Assignment4
 * Programmar: Che-Ping Chien
 * Date: 2026-11-08
 * Description: This file is the present as a data acquisition device, sending the data of Env Sensor,
 * bettery voltage,Imu XYZ value and recording raw bytes value to mqtt server.
 */
#include <M5Unified.h>
#include <M5UnitENV.h>
// I2C Pins for the external I2C port
#define EXT_SDA 32
#define EXT_SCL 33

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
//-------Assignment 4 variable---------------------------------
unsigned long lastReconnectTime = 0; 
unsigned long lastEnvTime = 0;
unsigned long lastImuTime = 0;
unsigned long lastwifiTime = 0;
static const int Imu_rate = 500;
static const int Env_rate = 3000;
static const int Audio_pause = 5000;
unsigned long lastAudioTime = 0;
unsigned long lastEnvMessage = 0;
bool is_recording = true;
//-------------audio variable----------------------------
static constexpr const size_t record_number = 100;
static constexpr const size_t record_length = 480;
static constexpr const size_t record_size = record_number * record_length;
static constexpr const size_t record_samplerate = 44100;
static int16_t prev_y[record_length];
static int16_t prev_h[record_length];
static size_t rec_record_idx = 2;
static size_t draw_record_idx = 0;
static int16_t *rec_data;
//-------------------------------------------------------
//--------------the Mqtt variable setting------------------
const char *ssid = "Cloudwifi-327-B";
const char *password = "";//2892607895
std::string mqtt_username = "cchien0616";
std::string mqtt_password = "0616";
const char *mqtt_broker = "p07da41d.ala.us-east-1.emqxsl.com";
const int mqtt_port = 8883;
const std::string mqtt_base = "SENG3030/Friday/" + mqtt_username + "/";
const std::string mqtt_battery = mqtt_base + "battery";
const std::string mqtt_qmp_temperature = mqtt_base + "qmp_temperature";
const std::string mqtt_qmp_pressure = mqtt_base + "pressure";
const std::string mqtt_qmp_altitude = mqtt_base + "altitude";
const std::string mqtt_sht_temperature = mqtt_base + "sht_temperature";
const std::string mqtt_sht_humidity = mqtt_base + "humidity";
const std::string mqtt_imu_accel = mqtt_base + "accel";
const std::string mqtt_imu_gyro = mqtt_base + "gyro";
bool isPublished = false;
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
char mqtt_buffer[40];
char imu_buffer[128];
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

//------------------------------------------------
//--------------Sensor vairable setting-----------
// SHT30 Humidity and Temperature I2C sensor
SHT3X sht3x;
// QMP6988 Pressure and Temperature I2C sensor
QMP6988 qmp;
// Flag that ENV was set up
bool env_ok = false;
//------------------------------------------------

// Function: publishHTPAB()
// Description: publishing the bettery voltage, temperature, humidity,
// pressure and altitude to mqtt server
// Paramaters: none
// Return: none
void publishHTPAB()
{
  int voltage = M5.Power.getBatteryVoltage();
  sprintf(mqtt_buffer, "%d mV", voltage);
  client.publish(mqtt_battery.c_str(), mqtt_buffer);

  if (sht3x.update())
  {
    sprintf(mqtt_buffer, "%0.2f C", sht3x.cTemp);
    client.publish(mqtt_sht_temperature.c_str(), mqtt_buffer);

    sprintf(mqtt_buffer, "%0.2f %%rH", sht3x.humidity);
    client.publish(mqtt_sht_humidity.c_str(), mqtt_buffer);
  }

  if (qmp.update())
  {
    sprintf(mqtt_buffer, "%0.2f C", qmp.cTemp);  
    client.publish(mqtt_qmp_temperature.c_str(), mqtt_buffer);

    sprintf(mqtt_buffer, "%0.2f Pa", qmp.pressure);
    client.publish(mqtt_qmp_pressure.c_str(), mqtt_buffer);

    sprintf(mqtt_buffer, "%.2f m", qmp.altitude);
    client.publish(mqtt_qmp_altitude.c_str(), mqtt_buffer);
  }
}

// Function: publishIMU()
// Description: publishing IMU XYZ value to mqtt server
// Paramaters: none
// Return: none
void publishIMU()
{
  auto imu_update = M5.Imu.update();
  if (imu_update)
  {
    auto data = M5.Imu.getImuData();
    // The data obtained by getImuData can be used as follows.
    float xa = data.accel.x; // accel x-axis value.
    float ya = data.accel.y; // accel y-axis value.
    float za = data.accel.z; // accel z-axis value.
    // data.accel.value; // accel 3values array [0]=x / [1]=y / [2]=z.
    float xg = data.gyro.x; // gyro x-axis value.
    float yg = data.gyro.y; // gyro y-axis value.
    float zg = data.gyro.z; // gyro z-axis value.
    // data.gyro.value; // gyro 3values array [0]=x / [1]=y / [2]=z.
    // data.value; // all sensor 9values array [0~2]=accel / [3~5]=gyro /
    // // [6~8]=mag

    sprintf(imu_buffer, "X: %0.2f Y: %0.2f Z: %0.2f", xa, ya, za);
    client.publish(mqtt_imu_accel.c_str(), imu_buffer);

    sprintf(imu_buffer, "X: %0.2f Y: %0.2f Z: %0.2f", xg, yg, zg);
    client.publish(mqtt_imu_gyro.c_str(), imu_buffer);
  }
}

// Function: etup_unit_env()
// Description: setup function of Env sensor
// Paramaters: none
// Return: none
void setup_unit_env()
{
  Serial.println("** Setting Up Unit ENV **");
  if (!qmp.begin(&Wire, QMP6988_SLAVE_ADDRESS_L, EXT_SDA, EXT_SCL, 400000U))
  {
    Serial.println("Couldn't find QMP6988");
    return;
  }
  if (!sht3x.begin(&Wire, SHT3X_I2C_ADDR, EXT_SDA, EXT_SCL, 400000U))
  {
    Serial.println("Couldn't find SHT3X");
    return;
  }
  env_ok = true;
}

// Function: audioSetup()
// Description: setup function of audio, M5 stack screen,
// and memory allocate for recording data
// Paramaters: none
// Return: none
void audioSetup()
{
  M5.Display.startWrite();
  M5.Display.setRotation(1);
  M5.Display.setTextDatum(top_center);
  M5.Display.setTextColor(WHITE);
  M5.Display.setFont(&fonts::FreeSansBoldOblique12pt7b);

  // memory allocated for recording data
  rec_data = (typeof(rec_data))heap_caps_malloc(record_size * sizeof(int16_t), MALLOC_CAP_8BIT);
  memset(rec_data, 0, record_size * sizeof(int16_t));
  M5.Speaker.setVolume(255);

  /// Since the microphone and speaker cannot be used at the same time,
  // turn
  /// off the speaker here.
  M5.Speaker.end();
  M5.Mic.begin();

  M5.Display.fillCircle(70, 15, 8, RED);
  M5.Display.drawString("REC", 120, 3);
}

// Function: publishENVIMU()
// Description: function of cycle publish IMU (every 0.5 sec) and snesor data (every 3 sec)
// Paramaters: none
// Return: none
void publishENVIMU()
{
  if (millis() - lastImuTime >= Imu_rate)
  {
    lastImuTime = millis();
    publishIMU();
  }
  if (millis() - lastEnvTime >= Env_rate)
  {
    lastEnvTime = millis();
    publishHTPAB();
    Serial.println("Publish to mqtt");
  }
}

// Function: updateAudioandScreen()
// Description: function of cycle M5stack screen for audio recording
// Paramaters: none
// Return: none
void updateAudioandScreen()
{
  if (M5.Mic.isEnabled())
  {
    static constexpr int shift = 6;
    auto data = &rec_data[rec_record_idx * record_length];
    if (M5.Mic.record(data, record_length, record_samplerate))
    {
      data = &rec_data[draw_record_idx * record_length];

      int32_t w = M5.Display.width();
      if (w > record_length - 1)
      {
        w = record_length - 1;
      }
      for (int32_t x = 0; x < w; ++x)
      {
        M5.Display.writeFastVLine(x, prev_y[x], prev_h[x], TFT_BLACK);
        int32_t y1 = (data[x] >> shift);
        int32_t y2 = (data[x + 1] >> shift);
        if (y1 > y2)
        {
          int32_t tmp = y1;
          y1 = y2;
          y2 = tmp;
        }
        int32_t y = ((M5.Display.height()) >> 1) + y1;
        int32_t h = ((M5.Display.height()) >> 1) + y2 + 1 - y;
        prev_y[x] = y;
        prev_h[x] = h;
        M5.Display.writeFastVLine(x, prev_y[x], prev_h[x], WHITE);
      }

      M5.Display.display();
      M5.Display.fillCircle(70, 15, 8, RED);
      M5.Display.drawString("REC", 120, 3);

      // Circular buffer refresh, the reason is if click button A, device will replay, but rather than replay all the recording,
      // just the piece of voice inside the buffer
      if (++draw_record_idx >= record_number)
      {
        draw_record_idx = 0;
      }
      if (++rec_record_idx >= record_number)
      {
        rec_record_idx = 0;
      }
    }
  }
}

// Function: publishAudio()
// Description: publish recorded audio as 200 chunks data to mqtt server
// and inside nonstop to send the data of env sensor and imu xyz value
// Paramaters: none
// Return: none
void publishAudio()
{
  // start from the button A click and loop to hte end in record_number(100 indexs)
  for (int i = rec_record_idx; i < record_number; i++)
  {
    client.publish((mqtt_base + "audio").c_str(), (byte *)&rec_data[i * record_length], record_length * sizeof(int16_t));
  }
  // start from 0 and loop to the click button A position in 100 indexs
  for (int i = 0; i < rec_record_idx; i++)
  {
    client.publish((mqtt_base + "audio").c_str(), (byte *)&rec_data[i * record_length], record_length * sizeof(int16_t));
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


  // Set Root CA certificate
  espClient.setCACert(ca_cert);
  client.setServer(mqtt_broker, mqtt_port);
  client.setKeepAlive(60);
  // the default size is 256 bytes
  client.setBufferSize(1200);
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
    }
    return;
  }
  client.loop();

  M5.update();
  if (is_recording == true)
  {
    updateAudioandScreen();
  }
  // Paused five sec when audio sending
  if (M5.BtnA.wasClicked())
  {
    is_recording = false;
    Serial.println("Uploading audio=======================================================================");
    publishAudio();
    is_recording = true;
    lastAudioTime = millis();
    Serial.println("Uploaded audio========================================================================");
  }

  if (millis() - lastAudioTime >= Audio_pause)
  {
    publishENVIMU();
  }

}
