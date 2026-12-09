/*
 * FILE                 : subscription_manager.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to manage the list of
 *     MQTT topics currently selected for subscription.
 */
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