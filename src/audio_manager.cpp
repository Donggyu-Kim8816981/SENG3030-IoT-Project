#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <string.h>

#include "audio_manager.h"

#define AUDIO_SAMPLE_COUNT (100U * 480U)
#define AUDIO_SAMPLE_RATE 44100U

static int16_t *audioData = NULL;

static size_t audioBytesReceived = 0;

static int audioReady = 0;

void setupAudio(void)
{
    size_t audioBufferSize;

    audioBufferSize =
        AUDIO_SAMPLE_COUNT *
        sizeof(int16_t);

    audioData =
        (int16_t *)heap_caps_malloc(
            audioBufferSize,
            MALLOC_CAP_8BIT
        );

    if (audioData == NULL)
    {
        Serial.println(
            "Failed to allocate audio buffer"
        );

        return;
    }

    memset(
        audioData,
        0,
        audioBufferSize
    );

    M5.Speaker.setVolume(255);
    M5.Speaker.begin();
}

void storePartnerAudio(
    const byte *payload,
    unsigned int length
)
{
    size_t audioBufferSize;

    if (audioData == NULL)
    {
        return;
    }

    audioBufferSize =
        AUDIO_SAMPLE_COUNT *
        sizeof(int16_t);

    // Prevent buffer overflow
    if (
        audioBytesReceived + length >
        audioBufferSize
    )
    {
        return;
    }

    memcpy(
        ((byte *)audioData) +
            audioBytesReceived,
        payload,
        length
    );

    audioBytesReceived += length;

    if (
        audioBytesReceived >=
        audioBufferSize
    )
    {
        audioReady = 1;
    }
}

int hasPartialAudio(void)
{
    if (audioBytesReceived > 0)
    {
        return 1;
    }

    return 0;
}

void markAudioReady(void)
{
    if (audioBytesReceived > 0)
    {
        audioReady = 1;
    }
}

void updateAudio(void)
{
    if (audioReady == 0)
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

    // Reset for next clip
    audioBytesReceived = 0;
    audioReady = 0;
}