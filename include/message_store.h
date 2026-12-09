/*
 * FILE                 : message_store.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file defines the received MQTT message structure and
 *     declares functions for storing and retrieving topic messages.
 */
#ifndef MESSAGE_STORE_H
#define MESSAGE_STORE_H

#define MAX_MESSAGES 20
#define MESSAGE_TOPIC_LENGTH 160
#define MESSAGE_VALUE_LENGTH 160

typedef struct
{
    char topic[MESSAGE_TOPIC_LENGTH];
    char value[MESSAGE_VALUE_LENGTH];

} ReceivedMessage;

void initializeMessageStore(void);

int storeMessage(
    const char *topic,
    const char *value
);

int getMessageCount(void);

const ReceivedMessage *getMessage(
    int index
);

const ReceivedMessage *findMessage(
    const char *topic
);

unsigned long getMessageVersion(void);

int getLatestMessageIndex(void);

#endif