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