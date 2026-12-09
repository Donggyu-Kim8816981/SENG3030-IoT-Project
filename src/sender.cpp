#include "config.h"
#include <M5UnitENV.h>

//-------Project variable---------------------------------
unsigned long lastEnvTime = 0;
unsigned long lastImuTime = 0;
unsigned long lastAudioTime = 0;
unsigned long lastEnvMessage = 0;
bool is_recording = true;
bool is_sending = true;

//-------------audio variable----------------------------
static int16_t prev_y[record_length];
static int16_t prev_h[record_length];
size_t rec_record_idx = 2;
static size_t draw_record_idx = 0;
int16_t *rec_data;
//-------------------------------------------------------
bool isPublished = false;
char mqtt_buffer[40];
char imu_buffer[128];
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
  M5.Display.setRotation(1);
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

}

// Function: publishENVIMU()
// Description: function of cycle publish IMU and snesor data (every 1 sec)
// Paramaters: none
// Return: none
void publishENVIMU()
{
  if (millis() - lastEnvTime >= Sensor_rate)
  {
    lastEnvTime = millis();
    publishHTPAB();
    publishIMU();
    Serial.println("Publish to mqtt");
  }
}

// Function: recordAudio()
// Description: function of cycle M5stack for audio recording
// Paramaters: none
// Return: none
void recordAudio()
{
  if (M5.Mic.isEnabled())
  {
    auto data = &rec_data[rec_record_idx * record_length];
    if (M5.Mic.record(data, record_length, record_samplerate))
    {
      // Circular buffer refresh, the reason is if click button A, device will replay, but rather than replay all the recording,
      // just the piece of voice inside the buffer
      if (++rec_record_idx >= record_number)
      {
        rec_record_idx = 0;
      }
    }
  }
}

// Function: publishAudio()
// Description: publish recorded audio as 100 chunks data to mqtt server
// and inside nonstop to send the data of env sensor and imu xyz value
// Paramaters: none
// Return: none
void publishAudio()
{
  //print numbytes data
  sprintf(mqtt_buffer, "numbytes: %d", record_size * sizeof(int16_t));
  client.publish(mqtt_mic_meta.c_str(), mqtt_buffer);
  // start from the button A click and loop to hte end in record_number(100 indexs)
  for (int i = rec_record_idx; i < record_number; i++)
  {
    client.publish((mqtt_base + "mic/bytes").c_str(), (byte *)&rec_data[i * record_length], record_length * sizeof(int16_t));
  }
  // start from 0 and loop to the click button A position in 100 indexs
  for (int i = 0; i < rec_record_idx; i++)
  {
    client.publish((mqtt_base + "mic/bytes").c_str(), (byte *)&rec_data[i * record_length], record_length * sizeof(int16_t));
  }
}

// Function: updateStatusScreen()
// Description: update the M5stack screen to show the status of sending data and backgorund color, 
// green for sending and blue for no sending 
// Paramaters: none
// Return: none
void updateStatusScreen()
{
  M5.Display.setTextDatum(top_left);

  if (is_sending)
  {
    M5.Display.fillScreen(GREEN);
    M5.Display.setTextColor(WHITE);
    M5.Display.drawString("Sending", 5, 5);
  }
  else
  {
    M5.Display.fillScreen(BLUE);
    M5.Display.setTextColor(WHITE);
    M5.Display.drawString("Not Sending", 5, 5);
  }

}

// Function: powerButtonClick()
// Description: by clicking the power button to switch the flag.
// and print the Status On and Off
// Paramaters: none
// Return: none
void powerButtonClick()
{
  if (M5.BtnPWR.wasClicked())
  {
    is_sending = !is_sending;

    if(is_sending)
    {
      Serial.println("Sending data ON");
    }
    else
    {
      Serial.println("Stop sending data OFF");
    }

    updateStatusScreen();
  }
}