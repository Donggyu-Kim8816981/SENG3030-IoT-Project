#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <Arduino.h>

void setupAudio(void);

void storePartnerAudio(const byte *payload, unsigned int length);

void updateAudio(void);

int hasPartialAudio(void);

void markAudioReady(void);

void playReadyBeep(void);

#endif