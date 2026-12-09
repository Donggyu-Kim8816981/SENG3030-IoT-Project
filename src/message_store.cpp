/*
 * FILE                 : message_store.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file stores MQTT messages by topic and updates existing
 *     values when additional messages arrive on the same topic.
 *     It also tracks the most recently received message.
 */
#include <string.h>

#include "message_store.h"

static ReceivedMessage messages[
    MAX_MESSAGES
];

static int messageCount = 0;

static unsigned long messageVersion = 0;

static int latestMessageIndex = -1;

/*
 * FUNCTION            : initializeMessageStore
 * DESCRIPTION         :
 *     Initializes the MQTT message storage and resets all stored
 *     messages and tracking values.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void initializeMessageStore(void)
{
    int i;

    messageCount = 0;
    messageVersion = 0;
    latestMessageIndex = -1;

    for (i = 0; i < MAX_MESSAGES; i++)
    {
        messages[i].topic[0] = '\0';
        messages[i].value[0] = '\0';
    }
}

/*
 * FUNCTION            : storeMessage
 * DESCRIPTION         :
 *     Stores a received MQTT topic and value. If the topic already
 *     exists, its stored value is updated instead of adding a new entry.
 * PARAMETERS          :
 *     const char *topic : MQTT topic associated with the message
 *     const char *value : message value received on the topic
 * RETURNS             :
 *     int : 1 if the message was stored successfully, otherwise 0
 */
int storeMessage(
    const char *topic,
    const char *value
)
{
    int i;

    if (
        topic == NULL ||
        value == NULL
    )
    {
        return 0;
    }

    if (topic[0] == '\0')
    {
        return 0;
    }

    // Update an existing topic
    for (i = 0; i < messageCount; i++)
    {
        if (
            strcmp(
                messages[i].topic,
                topic
            ) == 0
        )
        {
            strncpy(
                messages[i].value,
                value,
                MESSAGE_VALUE_LENGTH - 1
            );

            messages[i].value[
                MESSAGE_VALUE_LENGTH - 1
            ] = '\0';

            latestMessageIndex = i;
            messageVersion++;

            return 1;
        }
    }

    // Add a new topic
    if (
        messageCount >=
        MAX_MESSAGES
    )
    {
        return 0;
    }

    strncpy(
        messages[messageCount].topic,
        topic,
        MESSAGE_TOPIC_LENGTH - 1
    );

    messages[messageCount].topic[
        MESSAGE_TOPIC_LENGTH - 1
    ] = '\0';

    strncpy(
        messages[messageCount].value,
        value,
        MESSAGE_VALUE_LENGTH - 1
    );

    messages[messageCount].value[
        MESSAGE_VALUE_LENGTH - 1
    ] = '\0';

    latestMessageIndex = messageCount;

    messageCount++;
    messageVersion++;

    return 1;
}

/*
 * FUNCTION            : getMessageCount
 * DESCRIPTION         :
 *     Returns the number of MQTT topic messages currently stored.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : number of stored messages
 */
int getMessageCount(void)
{
    return messageCount;
}

/*
 * FUNCTION            : getMessage
 * DESCRIPTION         :
 *     Retrieves a stored MQTT message using its array index.
 * PARAMETERS          :
 *     int index : index of the stored message to retrieve
 * RETURNS             :
 *     const ReceivedMessage * : pointer to the requested message,
 *                               or NULL if the index is invalid
 */
const ReceivedMessage *getMessage(
    int index
)
{
    if (
        index < 0 ||
        index >= messageCount
    )
    {
        return NULL;
    }

    return &messages[index];
}

/*
 * FUNCTION            : findMessage
 * DESCRIPTION         :
 *     Searches the message store for a message matching the specified
 *     MQTT topic.
 * PARAMETERS          :
 *     const char *topic : MQTT topic to search for
 * RETURNS             :
 *     const ReceivedMessage * : pointer to the matching message,
 *                               or NULL if no match is found
 */
const ReceivedMessage *findMessage(
    const char *topic
)
{
    int i;

    if (topic == NULL)
    {
        return NULL;
    }

    for (i = 0; i < messageCount; i++)
    {
        if (
            strcmp(
                messages[i].topic,
                topic
            ) == 0
        )
        {
            return &messages[i];
        }
    }

    return NULL;
}

/*
 * FUNCTION            : getMessageVersion
 * DESCRIPTION         :
 *     Returns the message version counter used to detect when a new
 *     MQTT message has been received or updated.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     unsigned long : current message version number
 */
unsigned long getMessageVersion(void)
{
    return messageVersion;
}

/*
 * FUNCTION            : getLatestMessageIndex
 * DESCRIPTION         :
 *     Returns the index of the most recently received or updated
 *     MQTT message.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : index of the latest message, or -1 if no message exists
 */
int getLatestMessageIndex(void)
{
    return latestMessageIndex;
}