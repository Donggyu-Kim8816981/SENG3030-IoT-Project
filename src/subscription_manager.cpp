/*
 * FILE                 : subscription_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file stores and manages MQTT topic subscriptions selected
 *     by the Control Panel, including adding, removing, finding, and
 *     retrieving subscribed topics.
 */
#include <string.h>

#include "subscription_manager.h"

// Stores the topics currently selected by the Control Panel
static char subscriptions
    [MAX_SUBSCRIPTIONS]
    [SUBSCRIPTION_TOPIC_LENGTH];

static int subscriptionCount = 0;

void initializeSubscriptions(void)
{
    int i;

    subscriptionCount = 0;

    for (i = 0; i < MAX_SUBSCRIPTIONS; i++)
    {
        subscriptions[i][0] = '\0';
    }
}

int addSubscription(const char *topic)
{
    if (topic == NULL)
    {
        return 0;
    }

    if (topic[0] == '\0')
    {
        return 0;
    }

    // Do not add the same topic twice
    if (hasSubscription(topic))
    {
        return 1;
    }

    if (
        subscriptionCount >=
        MAX_SUBSCRIPTIONS
    )
    {
        return 0;
    }

    strncpy(
        subscriptions[subscriptionCount],
        topic,
        SUBSCRIPTION_TOPIC_LENGTH - 1
    );

    subscriptions[subscriptionCount]
        [SUBSCRIPTION_TOPIC_LENGTH - 1] = '\0';

    subscriptionCount++;

    return 1;
}

int removeSubscription(const char *topic)
{
    int i;
    int j;

    if (topic == NULL)
    {
        return 0;
    }

    for (
        i = 0;
        i < subscriptionCount;
        i++
    )
    {
        if (
            strcmp(
                subscriptions[i],
                topic
            ) == 0
        )
        {
            // Move the remaining topics forward
            for (
                j = i;
                j < subscriptionCount - 1;
                j++
            )
            {
                strcpy(
                    subscriptions[j],
                    subscriptions[j + 1]
                );
            }

            subscriptionCount--;

            subscriptions
                [subscriptionCount][0] = '\0';

            return 1;
        }
    }

    return 0;
}

int hasSubscription(const char *topic)
{
    int i;

    if (topic == NULL)
    {
        return 0;
    }

    for (
        i = 0;
        i < subscriptionCount;
        i++
    )
    {
        if (
            strcmp(
                subscriptions[i],
                topic
            ) == 0
        )
        {
            return 1;
        }
    }

    return 0;
}

int getSubscriptionCount(void)
{
    return subscriptionCount;
}

const char *getSubscription(int index)
{
    if (
        index < 0 ||
        index >= subscriptionCount
    )
    {
        return NULL;
    }

    return subscriptions[index];
}