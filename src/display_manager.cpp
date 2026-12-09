/*
 * FILE                 : display_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file manages the dynamic device GUI. It displays received
 *     MQTT topics and values, updates messages from the active topic,
 *     controls display locking, and preserves the data-sending
 *     background colour used by the device.
 */
#include <M5Unified.h>

#include <stdio.h>
#include <string.h>

#include "display_manager.h"
#include "message_store.h"


#define MESSAGE_AREA_TOP 28

#define TOPIC_CHARS_PER_LINE 32

#define MAX_TOPIC_DISPLAY_CHARS 64

#define VALUE_DISPLAY_LENGTH 48


static int displayLocked = 0;

static int activeMessageIndex = -1;

static unsigned long lastSeenMessageVersion = 0;

static int displayDirty = 0;

static uint32_t backgroundColor = TFT_BLUE;


static void clearMessageArea(void);

static void drawCurrentMessage(void);

static void buildTopicLines(
    const char *topic,
    char *line1,
    char *line2
);

/*
 * FUNCTION            : setupDisplay
 * DESCRIPTION         :
 *     Initializes the device display, sets the default background
 *     colour, and resets the display locking state.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void setupDisplay(void)
{
    M5.Display.setRotation(1);

    backgroundColor = TFT_BLUE;

    M5.Display.fillScreen(
        backgroundColor
    );

    M5.Display.setTextColor(
        TFT_WHITE,
        backgroundColor
    );

    M5.Display.setTextDatum(
        middle_center
    );

    M5.Display.setTextSize(1);

    displayLocked = 0;
    activeMessageIndex = -1;
    lastSeenMessageVersion =
        getMessageVersion();

    displayDirty = 0;
}

/*
 * FUNCTION            : showConnectingMessage
 * DESCRIPTION         :
 *     Displays a connecting message in the message area while the
 *     device establishes its network and MQTT connections.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void showConnectingMessage(void)
{
    clearMessageArea();

    M5.Display.setTextColor(
        TFT_WHITE,
        backgroundColor
    );

    M5.Display.setTextDatum(
        middle_center
    );

    M5.Display.setTextSize(1);

    M5.Display.drawString(
        "Connecting...",
        M5.Display.width() / 2,
        (
            MESSAGE_AREA_TOP +
            M5.Display.height()
        ) / 2
    );

    displayDirty = 0;
}

/*
 * FUNCTION            : updateDisplay
 * DESCRIPTION         :
 *     Checks for newly received MQTT messages and updates the display
 *     according to the current display locking state.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void updateDisplay(void)
{
    unsigned long currentVersion;
    int latestIndex;

    const ReceivedMessage *latestMessage;
    const ReceivedMessage *activeMessage;

    currentVersion =
        getMessageVersion();

    // A new MQTT message has arrived
    if (
        currentVersion !=
        lastSeenMessageVersion
    )
    {
        latestIndex =
            getLatestMessageIndex();

        latestMessage =
            getMessage(
                latestIndex
            );

        if (latestMessage != NULL)
        {
            // If unlocked, the new topic becomes
            // the displayed topic
            if (!displayLocked)
            {
                activeMessageIndex =
                    latestIndex;

                displayLocked = 1;

                displayDirty = 1;
            }

            // If locked, only update the screen
            // when the same topic sends new data
            else
            {
                activeMessage =
                    getMessage(
                        activeMessageIndex
                    );

                if (
                    activeMessage != NULL &&
                    strcmp(
                        activeMessage->topic,
                        latestMessage->topic
                    ) == 0
                )
                {
                    displayDirty = 1;
                }
            }
        }

        lastSeenMessageVersion =
            currentVersion;
    }

    if (displayDirty)
    {
        drawCurrentMessage();

        displayDirty = 0;
    }
}

/*
 * FUNCTION            : unlockDisplay
 * DESCRIPTION         :
 *     Unlocks the current displayed topic so that the next received
 *     MQTT message can become the active displayed message.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void unlockDisplay(void)
{
    displayLocked = 0;

    activeMessageIndex = -1;

    // Keep the current screen visible.
    // The next MQTT message will replace it.
}

/*
 * FUNCTION            : isDisplayLocked
 * DESCRIPTION         :
 *     Checks whether the display is currently locked to an active
 *     MQTT topic.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : 1 if the display is locked, otherwise 0
 */
int isDisplayLocked(void)
{
    return displayLocked;
}

/*
 * FUNCTION            : setDisplayBackgroundColor
 * DESCRIPTION         :
 *     Updates the background colour used by the dynamic message area
 *     and marks the current display contents for redraw.
 * PARAMETERS          :
 *     uint32_t color : new display background colour
 * RETURNS             :
 *     void
 */
void setDisplayBackgroundColor(
    uint32_t color
)
{
    if (
        backgroundColor != color
    )
    {
        backgroundColor = color;

        // Part 1 may clear the whole screen
        // when sending status changes.
        // Redraw our message area afterwards.
        displayDirty = 1;
    }
}

/*
 * FUNCTION            : clearMessageArea
 * DESCRIPTION         :
 *     Clears only the portion of the screen used to display received
 *     MQTT topic and value information.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void clearMessageArea(void)
{
    int width;
    int height;

    width =
        M5.Display.width();

    height =
        M5.Display.height();

    M5.Display.fillRect(
        0,
        MESSAGE_AREA_TOP,
        width,
        height - MESSAGE_AREA_TOP,
        backgroundColor
    );
}

/*
 * FUNCTION            : drawCurrentMessage
 * DESCRIPTION         :
 *     Draws the currently active MQTT topic and its most recent value
 *     in the device message area.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void drawCurrentMessage(void)
{
    const ReceivedMessage *message;

    char topicLine1[
        TOPIC_CHARS_PER_LINE + 1
    ];

    char topicLine2[
        TOPIC_CHARS_PER_LINE + 1
    ];

    char value[
        VALUE_DISPLAY_LENGTH + 1
    ];

    int valueLength;

    clearMessageArea();

    M5.Display.setTextColor(
        TFT_WHITE,
        backgroundColor
    );

    M5.Display.setTextDatum(
        middle_center
    );


    message =
        getMessage(
            activeMessageIndex
        );


    if (message == NULL)
    {
        M5.Display.setTextSize(1);

        M5.Display.drawString(
            "Waiting for message",
            M5.Display.width() / 2,
            80
        );

        return;
    }


    buildTopicLines(
        message->topic,
        topicLine1,
        topicLine2
    );


    // Topic
    M5.Display.setTextSize(1);

    if (topicLine2[0] == '\0')
    {
        M5.Display.drawString(
            topicLine1,
            M5.Display.width() / 2,
            48
        );
    }
    else
    {
        M5.Display.drawString(
            topicLine1,
            M5.Display.width() / 2,
            42
        );

        M5.Display.drawString(
            topicLine2,
            M5.Display.width() / 2,
            58
        );
    }


    // Value
    strncpy(
        value,
        message->value,
        VALUE_DISPLAY_LENGTH
    );

    value[
        VALUE_DISPLAY_LENGTH
    ] = '\0';


    valueLength =
        strlen(value);


    if (valueLength <= 18)
    {
        M5.Display.setTextSize(2);
    }
    else
    {
        M5.Display.setTextSize(1);
    }


    M5.Display.drawString(
        value,
        M5.Display.width() / 2,
        98
    );
}

/*
 * FUNCTION            : buildTopicLines
 * DESCRIPTION         :
 *     Formats a long MQTT topic into up to two shorter lines so that
 *     the topic can be displayed clearly on the device screen.
 * PARAMETERS          :
 *     const char *topic : MQTT topic to format
 *     char *line1       : buffer for the first display line
 *     char *line2       : buffer for the second display line
 * RETURNS             :
 *     void
 */
static void buildTopicLines(
    const char *topic,
    char *line1,
    char *line2
)
{
    const char *start;

    int topicLength;
    int displayLength;
    int firstLength;
    int secondLength;


    line1[0] = '\0';
    line2[0] = '\0';


    if (topic == NULL)
    {
        return;
    }


    topicLength =
        strlen(topic);


    start = topic;


    // Keep the last part of long MQTT topics
    if (
        topicLength >
        MAX_TOPIC_DISPLAY_CHARS
    )
    {
        start =
            topic +
            (
                topicLength -
                MAX_TOPIC_DISPLAY_CHARS
            );
    }


    displayLength =
        strlen(start);


    if (
        displayLength <=
        TOPIC_CHARS_PER_LINE
    )
    {
        strncpy(
            line1,
            start,
            TOPIC_CHARS_PER_LINE
        );

        line1[
            TOPIC_CHARS_PER_LINE
        ] = '\0';

        return;
    }


    firstLength =
        TOPIC_CHARS_PER_LINE;


    memcpy(
        line1,
        start,
        firstLength
    );

    line1[firstLength] = '\0';


    secondLength =
        displayLength -
        firstLength;


    if (
        secondLength >
        TOPIC_CHARS_PER_LINE
    )
    {
        secondLength =
            TOPIC_CHARS_PER_LINE;
    }


    memcpy(
        line2,
        start + firstLength,
        secondLength
    );

    line2[secondLength] = '\0';


    // Show that the beginning was shortened
    if (start != topic)
    {
        line1[0] = '.';
        line1[1] = '.';
        line1[2] = '.';
    }
}