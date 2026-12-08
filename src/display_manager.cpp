#include <M5Unified.h>
#include <stdio.h>

#include "display_manager.h"
#include "sensor_data.h"

// Display pages
#define PAGE_COUNT 4

// Text positions
#define TITLE_Y 15
#define LINE1_Y 45
#define LINE2_Y 70
#define LINE3_Y 95
#define LINE4_Y 120

static int currentPage = 0;

static int pageChanged = 1;
static int valuesChanged = 0;

static void drawPage(void);
static void drawValues(void);
static void drawLine(int32_t y, const char *text);

void setupDisplay(void)
{
    M5.Display.setRotation(1);
    M5.Display.setTextColor(GREEN);
    M5.Display.setTextDatum(middle_center);
    M5.Display.setFont(&fonts::FreeSansBold9pt7b);
    M5.Display.setTextSize(1);
    M5.Display.clear();

    pageChanged = 1;
}

void showConnectingMessage(void)
{
    drawLine(LINE2_Y, "connecting");
}

void checkButtons(void)
{
    if (M5.BtnA.wasPressed())
    {
        currentPage++;

        if (currentPage >= PAGE_COUNT)
        {
            currentPage = 0;
        }

        pageChanged = 1;
    }
}

void markValuesChanged(void)
{
    valuesChanged = 1;
}

void updateDisplay(void)
{
    if (pageChanged)
    {
        drawPage();

        pageChanged = 0;
        valuesChanged = 0;
    }
    else if (valuesChanged)
    {
        drawValues();

        valuesChanged = 0;
    }
}

static void drawPage(void)
{
    M5.Display.clear();
    M5.Display.setTextColor(GREEN);

    if (currentPage == 0)
    {
        M5.Display.drawString(
            "SHT30 Sensor  1/4",
            120,
            TITLE_Y
        );
    }
    else if (currentPage == 1)
    {
        M5.Display.drawString(
            "QMP6988 Sensor  2/4",
            120,
            TITLE_Y
        );
    }
    else if (currentPage == 2)
    {
        M5.Display.drawString(
            "Motion Sensor  3/4",
            120,
            TITLE_Y
        );
    }
    else
    {
        M5.Display.drawString(
            "Device  4/4",
            120,
            TITLE_Y
        );
    }

    drawValues();
}

static void drawValues(void)
{
    char line[128];

    M5.Display.setTextColor(WHITE);

    if (currentPage == 0)
    {
        snprintf(
            line,
            sizeof(line),
            "Temperature: %s",
            sensorData.shtTemperature
        );

        drawLine(LINE1_Y, line);

        snprintf(
            line,
            sizeof(line),
            "Humidity: %s",
            sensorData.humidity
        );

        drawLine(LINE2_Y, line);
    }
    else if (currentPage == 1)
    {
        snprintf(
            line,
            sizeof(line),
            "Temperature: %s",
            sensorData.qmpTemperature
        );

        drawLine(LINE1_Y, line);

        snprintf(
            line,
            sizeof(line),
            "Pressure: %s",
            sensorData.pressure
        );

        drawLine(LINE2_Y, line);

        snprintf(
            line,
            sizeof(line),
            "Altitude: %s",
            sensorData.altitude
        );

        drawLine(LINE3_Y, line);
    }
    else if (currentPage == 2)
    {
        drawLine(
            LINE1_Y,
            "Accelerometer"
        );

        drawLine(
            LINE2_Y,
            sensorData.accel
        );

        drawLine(
            LINE3_Y,
            "Gyroscope"
        );

        drawLine(
            LINE4_Y,
            sensorData.gyro
        );
    }
    else
    {
        snprintf(
            line,
            sizeof(line),
            "Battery: %s",
            sensorData.battery
        );

        drawLine(LINE1_Y, line);

        snprintf(
            line,
            sizeof(line),
            "Status: %s",
            sensorData.status
        );

        drawLine(LINE2_Y, line);
    }
}

static void drawLine(
    int32_t y,
    const char *text
)
{
    // Clear the previous text
    M5.Display.fillRect(
        0,
        y - 12,
        M5.Display.width(),
        24,
        TFT_BLACK
    );

    M5.Display.drawString(
        text,
        120,
        y
    );
}