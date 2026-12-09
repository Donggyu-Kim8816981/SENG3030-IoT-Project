/*
 * FILE                 : audio_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file manages audio buffer memory, received audio data,
 *     speaker playback, and the ready beep used after shake detection.
 */
#include <M5Unified.h>
#include <esp_heap_caps.h>

#include <string.h>

#include "audio_manager.h"


#define AUDIO_SAMPLE_COUNT \
    (100U * 480U)

#define AUDIO_SAMPLE_RATE \
    44100U


static int16_t *audioData = NULL;

static size_t audioBytesReceived = 0;

static int audioReady = 0;


void setupAudio(void)
{
    audioData =
        (int16_t *)heap_caps_malloc(
            AUDIO_SAMPLE_COUNT *
            sizeof(int16_t),
            MALLOC_CAP_8BIT
        );

    if (audioData == NULL)
    {
        Serial.println(
            "Failed to allocate audio memory"
        );

        return;
    }

    memset(
        audioData,
        0,
        AUDIO_SAMPLE_COUNT *
        sizeof(int16_t)
    );

    audioBytesReceived = 0;

    audioReady = 0;

    M5.Speaker.setVolume(
        255
    );

    M5.Speaker.begin();

    Serial.println(
        "Audio manager ready"
    );
}


void storePartnerAudio(
    const byte *payload,
    unsigned int length
)
{
    size_t maximumBytes;

    if (
        audioData == NULL ||
        payload == NULL ||
        length == 0
    )
    {
        return;
    }

    maximumBytes =
        AUDIO_SAMPLE_COUNT *
        sizeof(int16_t);

    // Ignore data that would exceed the audio buffer
    if (
        audioBytesReceived +
        length >
        maximumBytes
    )
    {
        Serial.println(
            "Audio buffer overflow prevented"
        );

        return;
    }

    memcpy(
        ((byte *)audioData) +
        audioBytesReceived,
        payload,
        length
    );

    audioBytesReceived +=
        length;

    // Mark the clip ready when the buffer is full
    if (
        audioBytesReceived >=
        maximumBytes
    )
    {
        audioReady = 1;
    }
}


void updateAudio(void)
{
    if (!audioReady)
    {
        return;
    }

    if (audioData == NULL)
    {
        return;
    }

    Serial.println(
        "Playing audio clip"
    );

    M5.Speaker.playRaw(
        audioData,
        audioBytesReceived /
            sizeof(int16_t),
        AUDIO_SAMPLE_RATE,
        false,
        1,
        0
    );

    // Prepare for the next audio clip
    audioBytesReceived = 0;

    audioReady = 0;
}


int hasPartialAudio(void)
{
    if (
        audioBytesReceived > 0
    )
    {
        return 1;
    }

    return 0;
}


void markAudioReady(void)
{
    if (
        audioBytesReceived > 0
    )
    {
        audioReady = 1;
    }
}


void playReadyBeep(void)
{
    M5.Speaker.tone(
        3000,
        120
    );
}