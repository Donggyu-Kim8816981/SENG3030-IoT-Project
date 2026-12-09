/*
 * FILE                 : sensor_publisher.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file is the data acquisition part of the device (from
 *     Che-Ping's main_marcus.cpp). Every second it sends the battery
 *     voltage, the ENV unit (SHT30 + QMP6988) values and the IMU XYZ
 *     values to SENG3030/Friday/<device>/sensor/... . A single click
 *     of the power button turns sending on and off, and the status
 *     is shown with the background colour: green for sending, blue
 *     for not sending. If the ENV unit is unplugged the other data is
 *     still sent and the unit is looked for again every 5 seconds.
 */
#include <M5Unified.h>
#include <M5UnitENV.h>

#include <stdio.h>
#include <string>

#include "sensor_publisher.h"
#include "mqtt_manager.h"
#include "mic_manager.h"
#include "display_manager.h"
#include "secrets.h"

// I2C Pins for the external I2C port
#define EXT_SDA 32
#define EXT_SCL 33
#define ENV_I2C_SPEED 400000U

// height of the status bar at the top of the screen; the display
// manager draws the received messages below it
#define STATUS_TEXT_X 5
#define STATUS_TEXT_Y 5
// large enough to read from a normal distance, still inside the bar
#define STATUS_TEXT_SIZE 2

//-------Assignment 4 variable---------------------------------
static unsigned long lastEnvTime = 0;
static const int Sensor_rate = 1000;
// how often to look for an unplugged ENV unit again
static const int Env_retry_rate = 5000;
static unsigned long lastEnvRetryTime = 0;
static bool is_sending = true;
//-------------------------------------------------------

static const std::string mqtt_base =
    std::string(MQTT_TOPIC_ROOT) + "/" + MQTT_USERNAME + "/";
static const std::string mqtt_battery = mqtt_base + "sensor/battery";
static const std::string mqtt_qmp_temperature = mqtt_base + "sensor/qmp_temperature";
static const std::string mqtt_qmp_pressure = mqtt_base + "sensor/qmp_pressure";
static const std::string mqtt_qmp_altitude = mqtt_base + "sensor/qmp_altitude";
static const std::string mqtt_sht_temperature = mqtt_base + "sensor/sht_temperature";
static const std::string mqtt_sht_humidity = mqtt_base + "sensor/sht_humidity";
static const std::string mqtt_imu_accel = mqtt_base + "sensor/imu_accel";
static const std::string mqtt_imu_gyro = mqtt_base + "sensor/imu_gyro";
static char mqtt_buffer[40];
static char imu_buffer[128];

//--------------Sensor vairable setting-----------
// SHT30 Humidity and Temperature I2C sensor
static SHT3X sht3x;
// QMP6988 Pressure and Temperature I2C sensor
static QMP6988 qmp;
// Flag that ENV was set up
static bool env_ok = false;
//------------------------------------------------

static void setup_unit_env(void);

static void publishHTPAB(void);

static void publishIMU(void);

static void publishENVIMU(void);

static void updateStatusScreen(void);

static void powerButtonClick(void);

/*
 * FUNCTION            : setupSensorPublisher
 * DESCRIPTION         :
 *     Looks for the ENV unit and shows the starting sending status.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void setupSensorPublisher(void)
{
  setup_unit_env();
  lastEnvRetryTime = millis();

  updateStatusScreen();
}

/*
 * FUNCTION            : updateSensorPublisher
 * DESCRIPTION         :
 *     Runs every loop: checks the power button and sends the sensor
 *     data every second while sending is on. Nothing is sent while
 *     an audio clip is being sent or the MQTT connection is down.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void updateSensorPublisher(void)
{
  powerButtonClick();

  if (is_sending && isMqttConnected() && !isMicSending())
  {
    publishENVIMU();
  }
}

/*
 * FUNCTION            : setup_unit_env
 * DESCRIPTION         :
 *     Setup function of the ENV sensor (QMP6988 and SHT30) on the
 *     external I2C port. Sets env_ok when both are found.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void setup_unit_env(void)
{
  Serial.println("** Setting Up Unit ENV **");
  env_ok = false;
  if (!qmp.begin(&Wire, QMP6988_SLAVE_ADDRESS_L, EXT_SDA, EXT_SCL, ENV_I2C_SPEED))
  {
    Serial.println("Couldn't find QMP6988");
    return;
  }
  if (!sht3x.begin(&Wire, SHT3X_I2C_ADDR, EXT_SDA, EXT_SCL, ENV_I2C_SPEED))
  {
    Serial.println("Couldn't find SHT3X");
    return;
  }
  env_ok = true;
}

/*
 * FUNCTION            : publishHTPAB
 * DESCRIPTION         :
 *     Publishes the battery voltage, temperature, humidity, pressure
 *     and altitude to the MQTT server. The battery is always sent.
 *     If the ENV unit is missing or stops answering (unplugged), its
 *     values are skipped and the unit is looked for again every
 *     5 seconds, so plugging it back in resumes sending.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void publishHTPAB(void)
{
  int voltage = M5.Power.getBatteryVoltage();
  sprintf(mqtt_buffer, "%d mV", voltage);
  publishMqttText(mqtt_battery.c_str(), mqtt_buffer);

  if (!env_ok)
  {
    // look for the ENV unit again every 5 sec
    if (millis() - lastEnvRetryTime >= Env_retry_rate)
    {
      lastEnvRetryTime = millis();
      Serial.println("**** Unit ENV not set up ****");
      setup_unit_env();
    }
    return;
  }

  if (sht3x.update())
  {
    sprintf(mqtt_buffer, "%0.2f C", sht3x.cTemp);
    publishMqttText(mqtt_sht_temperature.c_str(), mqtt_buffer);

    sprintf(mqtt_buffer, "%0.2f %%rH", sht3x.humidity);
    publishMqttText(mqtt_sht_humidity.c_str(), mqtt_buffer);
  }
  else
  {
    // the unit stopped answering, it was probably unplugged
    Serial.println("**** Unit ENV lost ****");
    env_ok = false;
    lastEnvRetryTime = millis();
    return;
  }

  if (qmp.update())
  {
    sprintf(mqtt_buffer, "%0.2f C", qmp.cTemp);
    publishMqttText(mqtt_qmp_temperature.c_str(), mqtt_buffer);

    sprintf(mqtt_buffer, "%0.2f Pa", qmp.pressure);
    publishMqttText(mqtt_qmp_pressure.c_str(), mqtt_buffer);

    sprintf(mqtt_buffer, "%.2f m", qmp.altitude);
    publishMqttText(mqtt_qmp_altitude.c_str(), mqtt_buffer);
  }
}

/*
 * FUNCTION            : publishIMU
 * DESCRIPTION         :
 *     Publishes the IMU accelerometer and gyroscope XYZ values to the
 *     MQTT server. The shake detection also reads the IMU, so the
 *     latest reading is used even when update() has no new sample.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void publishIMU(void)
{
  if (!M5.Imu.isEnabled())
  {
    return;
  }

  M5.Imu.update();
  auto data = M5.Imu.getImuData();
  // The data obtained by getImuData can be used as follows.
  float xa = data.accel.x; // accel x-axis value.
  float ya = data.accel.y; // accel y-axis value.
  float za = data.accel.z; // accel z-axis value.
  float xg = data.gyro.x; // gyro x-axis value.
  float yg = data.gyro.y; // gyro y-axis value.
  float zg = data.gyro.z; // gyro z-axis value.

  sprintf(imu_buffer, "X: %0.2f Y: %0.2f Z: %0.2f", xa, ya, za);
  publishMqttText(mqtt_imu_accel.c_str(), imu_buffer);

  sprintf(imu_buffer, "X: %0.2f Y: %0.2f Z: %0.2f", xg, yg, zg);
  publishMqttText(mqtt_imu_gyro.c_str(), imu_buffer);
}

/*
 * FUNCTION            : publishENVIMU
 * DESCRIPTION         :
 *     Publishes the IMU and sensor data once every second.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void publishENVIMU(void)
{
  if (millis() - lastEnvTime >= Sensor_rate)
  {
    lastEnvTime = millis();
    publishHTPAB();
    publishIMU();
    Serial.println("Publish to mqtt");
  }
}

/*
 * FUNCTION            : updateStatusScreen
 * DESCRIPTION         :
 *     Shows the sending status: paints the screen green for sending
 *     and blue for not sending, writes the status in the bar at the
 *     top, then tells the display manager the new background colour
 *     so it redraws the received message on it.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void updateStatusScreen(void)
{
  uint32_t color = is_sending ? TFT_GREEN : TFT_BLUE;

  M5.Display.fillScreen(color);
  M5.Display.setTextDatum(top_left);
  M5.Display.setTextSize(STATUS_TEXT_SIZE);
  M5.Display.setTextColor(TFT_WHITE, color);

  if (is_sending)
  {
    M5.Display.drawString("Sending", STATUS_TEXT_X, STATUS_TEXT_Y);
  }
  else
  {
    M5.Display.drawString("Not Sending", STATUS_TEXT_X, STATUS_TEXT_Y);
  }

  setDisplayBackgroundColor(color);
}

/*
 * FUNCTION            : powerButtonClick
 * DESCRIPTION         :
 *     A single click of the power button switches sending on and off,
 *     prints the new status and updates the status screen.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void powerButtonClick(void)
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
