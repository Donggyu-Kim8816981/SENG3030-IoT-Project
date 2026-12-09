#ifndef CONFIG_H
#define CONFIG_H

#include <M5Unified.h>
#include <M5UnitENV.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// I2C Pins for the external I2C port
#define EXT_SDA 32
#define EXT_SCL 33

//-----------constants value---------------------------
static const int Sensor_rate = 1000;
static const int Audio_pause = 5000;
static constexpr const size_t record_number = 100;
static constexpr const size_t record_length = 480;
static constexpr const size_t record_size = record_number * record_length;
static constexpr const size_t record_samplerate = 44100;
static constexpr const uint16_t mqttBufferSize = 10240; 
//-------Sender.cpp variable---------------------------------
extern unsigned long lastAudioTime;
extern unsigned long lastEnvMessage;
extern bool is_recording;
extern bool is_sending;
extern bool env_ok;
extern size_t rec_record_idx;
extern int16_t *rec_data;
//-----------------receiver.cpp variable------------------------------
extern bool micReceiving;     
extern bool micPlaying;       
extern bool pageChanged;      
extern bool valuesChanged;  
//--------------the Mqtt variable setting------------------
extern const std::string mqtt_base;
extern const std::string mqtt_battery;
extern const std::string mqtt_qmp_temperature;
extern const std::string mqtt_qmp_pressure;
extern const std::string mqtt_qmp_altitude;
extern const std::string mqtt_sht_temperature;
extern const std::string mqtt_sht_humidity;
extern const std::string mqtt_imu_accel;
extern const std::string mqtt_imu_gyro;
extern const std::string mqtt_mic_meta;
extern PubSubClient client;

//-------------------Sender.cpp Function-------------------
void setup_unit_env();
void audioSetup();
void publishHTPAB();
void publishIMU();
void publishENVIMU();
void recordAudio();
void publishAudio();
void updateStatusScreen();
void powerButtonClick();

//----------------- receiver.cpp: functions called from main.cpp -----------------
void mqttCallback(char *topic, byte *payload, unsigned int length);
void subscribePartnerData(void);
void setupDisplay(void);
void checkMicClip(void);
void playReadyBeep(void);
void drawPage(void);
void drawValues(void);

#endif