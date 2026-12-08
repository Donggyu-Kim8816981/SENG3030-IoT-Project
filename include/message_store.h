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