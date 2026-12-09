/*
 * FILE                 : mic_manager.h
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file declares the functions used to record the latest
 *     audio clip into a ring buffer and send it to the MQTT server
 *     when the front button is pressed. The same buffer is lent to
 *     the audio manager to hold clips received from other devices.
 */
#ifndef MIC_MANAGER_H
#define MIC_MANAGER_H

#include <Arduino.h>

void setupMic(void);

void updateMic(void);

int isMicSending(void);

int16_t *getMicBuffer(void);

size_t getMicBufferBytes(void);

uint32_t getMicSampleRate(void);

#endif
