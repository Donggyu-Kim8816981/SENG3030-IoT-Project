/*
 * FILE                 : audio_manager.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to manage received audio
 *     data, speaker playback, the ready notification beep, and the
 *     switching between the microphone and the speaker.
 */
#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <Arduino.h>

void setupAudio(void);

void storePartnerAudio(const byte *payload, unsigned int length);

void updateAudio(void);

int hasPartialAudio(void);

void markAudioReady(void);

void playReadyBeep(void);

int isAudioBusy(void);

int isMicOn(void);

void turnOnSpeaker(void);

void turnOnMic(void);

#endif
