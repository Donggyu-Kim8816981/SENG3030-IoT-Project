#ifndef SUBSCRIPTION_MANAGER_H
#define SUBSCRIPTION_MANAGER_H

#define MAX_SUBSCRIPTIONS 20
#define SUBSCRIPTION_TOPIC_LENGTH 160

void initializeSubscriptions(void);

int addSubscription(const char *topic);

int removeSubscription(const char *topic);

int hasSubscription(const char *topic);

int getSubscriptionCount(void);

const char *getSubscription(int index);

#endif