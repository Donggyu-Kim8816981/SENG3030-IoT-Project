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


int getMessageCount(void)
{
    return messageCount;
}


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


unsigned long getMessageVersion(void)
{
    return messageVersion;
}


int getLatestMessageIndex(void)
{
    return latestMessageIndex;
}