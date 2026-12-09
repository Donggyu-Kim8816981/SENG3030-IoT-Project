/*
 * FILE                 : display_manager.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to manage the dynamic
 *     device display and display locking behaviour.
 */
#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <stdint.h>

void setupDisplay(void);

void showConnectingMessage(void);

void updateDisplay(void);

void unlockDisplay(void);

int isDisplayLocked(void);

void setDisplayBackgroundColor(
    uint32_t color
);

#endif