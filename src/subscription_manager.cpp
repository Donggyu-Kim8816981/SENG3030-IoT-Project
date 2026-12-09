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

/*
 * FUNCTION            : initializeSubscriptions
 * DESCRIPTION         :
 *     Initializes the MQTT subscription storage and resets the
 *     current number of stored subscriptions.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void initializeSubscriptions(void)
{
    int i;

    subscriptionCount = 0;

    for (i = 0; i < MAX_SUBSCRIPTIONS; i++)
    {
        subscriptions[i][0] = '\0';
    }
}

/*
 * FUNCTION            : addSubscription
 * DESCRIPTION         :
 *     Adds a new MQTT topic to the subscription list if the topic
 *     is not already stored and space is available.
 * PARAMETERS          :
 *     const char *topic : MQTT topic to add to the subscription list
 * RETURNS             :
 *     int : 1 if the topic was added successfully, otherwise 0
 */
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

/*
 * FUNCTION            : removeSubscription
 * DESCRIPTION         :
 *     Removes the specified MQTT topic from the subscription list
 *     and shifts the remaining entries to keep the list organized.
 * PARAMETERS          :
 *     const char *topic : MQTT topic to remove from the subscription list
 * RETURNS             :
 *     int : 1 if the topic was removed successfully, otherwise 0
 */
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

/*
 * FUNCTION            : hasSubscription
 * DESCRIPTION         :
 *     Checks whether the specified MQTT topic is currently stored
 *     in the subscription list.
 * PARAMETERS          :
 *     const char *topic : MQTT topic to search for
 * RETURNS             :
 *     int : 1 if the topic is subscribed, otherwise 0
 */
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

/*
 * FUNCTION            : getSubscriptionCount
 * DESCRIPTION         :
 *     Returns the number of MQTT topics currently stored in the
 *     subscription list.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : number of stored subscriptions
 */
int getSubscriptionCount(void)
{
    return subscriptionCount;
}

/*
 * FUNCTION            : getSubscription
 * DESCRIPTION         :
 *     Retrieves a stored MQTT subscription topic using its array index.
 * PARAMETERS          :
 *     int index : index of the subscription to retrieve
 * RETURNS             :
 *     const char * : pointer to the stored topic, or NULL if the
 *                    index is invalid
 */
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