/*
 * FILE                 : audio_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file manages received audio data, speaker playback, and
 *     the ready beep used after shake detection. A received clip is
 *     stored in the microphone's ring buffer (there is not enough
 *     memory for a second 96 KB buffer), so the microphone is turned
 *     off while a clip arrives and plays, then back on afterwards.
 *     The switching between microphone and speaker comes from Ritik's
 *     code (main_ritik.cpp).
 */
#include <M5Unified.h>

#include <string.h>

#include "audio_manager.h"
#include "mic_manager.h"


// wait this long for the next piece
#define AUDIO_WAIT_MS 1000UL

#define SPEAKER_VOLUME 255

#define BEEP_FREQUENCY 3000
#define BEEP_DURATION_MS 120


static size_t audioBytesReceived = 0;

static int audioReady = 0;

// a received clip is arriving
static int audioReceiving = 0;

// a received clip is playing
static int audioPlaying = 0;

static unsigned long lastPieceTime = 0;

static int micOn = 0;

static int speakerOn = 0;

/*
 * FUNCTION            : setupAudio
 * DESCRIPTION         :
 *     Initializes the playback state and sets the speaker volume.
 *     The audio memory itself is the microphone's ring buffer.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void setupAudio(void)
{
    audioBytesReceived = 0;

    audioReady = 0;

    audioReceiving = 0;

    audioPlaying = 0;

    M5.Speaker.setVolume(
        SPEAKER_VOLUME
    );

    Serial.println(
        "Audio manager ready"
    );
}

/*
 * FUNCTION            : storePartnerAudio
 * DESCRIPTION         :
 *     Stores received audio bytes in the shared audio buffer. The
 *     microphone is turned off when the first piece of a clip
 *     arrives so it does not overwrite the clip.
 * PARAMETERS          :
 *     const byte *payload   : received audio data
 *     unsigned int length   : number of bytes received
 * RETURNS             :
 *     void
 */
void storePartnerAudio(
    const byte *payload,
    unsigned int length
)
{
    int16_t *audioData;
    size_t maximumBytes;

    audioData = getMicBuffer();

    if (
        audioData == NULL ||
        payload == NULL ||
        length == 0
    )
    {
        return;
    }

    // Still playing the last clip
    if (audioPlaying)
    {
        return;
    }

    maximumBytes =
        getMicBufferBytes();

    // Too big for the buffer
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

    // First piece: stop recording
    if (audioBytesReceived == 0)
    {
        M5.Mic.end();

        micOn = 0;

        audioReceiving = 1;

        Serial.println(
            "Receiving audio clip..."
        );
    }

    memcpy(
        ((byte *)audioData) +
        audioBytesReceived,
        payload,
        length
    );

    audioBytesReceived +=
        length;

    lastPieceTime = millis();

    // Buffer full: clip is ready
    if (
        audioBytesReceived >=
        maximumBytes
    )
    {
        audioReady = 1;
    }
}

/*
 * FUNCTION            : updateAudio
 * DESCRIPTION         :
 *     Runs every loop. Plays the stored clip once it is complete
 *     (mic/meta arrived, the buffer is full, or no piece arrived for
 *     a second), and turns the microphone back on when the speaker
 *     has finished.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void updateAudio(void)
{
    int16_t *audioData;

    // Speaker done: record again
    if (
        speakerOn &&
        !M5.Speaker.isPlaying() &&
        !audioReceiving
    )
    {
        turnOnMic();
    }

    // No meta message: play what arrived
    if (
        audioReceiving &&
        millis() - lastPieceTime >=
        AUDIO_WAIT_MS
    )
    {
        audioReady = 1;
    }

    if (!audioReady)
    {
        return;
    }

    audioData = getMicBuffer();

    if (audioData == NULL)
    {
        return;
    }

    turnOnSpeaker();

    Serial.print(
        "Playing audio clip, bytes received: "
    );

    Serial.println(
        audioBytesReceived
    );

    M5.Speaker.playRaw(
        audioData,
        audioBytesReceived /
            sizeof(int16_t),
        getMicSampleRate(),
        false,
        1,
        0
    );

    audioPlaying = 1;

    audioReceiving = 0;

    audioReady = 0;
}

/*
 * FUNCTION            : hasPartialAudio
 * DESCRIPTION         :
 *     Checks whether any audio data is currently stored in the
 *     audio buffer.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : 1 if partial audio data exists, otherwise 0
 */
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

/*
 * FUNCTION            : markAudioReady
 * DESCRIPTION         :
 *     Marks the currently stored audio data as ready for playback
 *     when at least one audio byte has been received.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void markAudioReady(void)
{
    if (
        audioReceiving &&
        audioBytesReceived > 0
    )
    {
        audioReady = 1;
    }
}

/*
 * FUNCTION            : playReadyBeep
 * DESCRIPTION         :
 *     Plays a short beep through the speaker to indicate that the
 *     device is ready to display the next received message.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void playReadyBeep(void)
{
    turnOnSpeaker();

    M5.Speaker.tone(
        BEEP_FREQUENCY,
        BEEP_DURATION_MS
    );
}

/*
 * FUNCTION            : isAudioBusy
 * DESCRIPTION         :
 *     Tells the microphone module whether the shared buffer is
 *     holding a clip from another device right now.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : 1 while a clip is arriving or playing, otherwise 0
 */
int isAudioBusy(void)
{
    if (
        audioReceiving ||
        audioPlaying
    )
    {
        return 1;
    }

    return 0;
}

/*
 * FUNCTION            : isMicOn
 * DESCRIPTION         :
 *     Tells the microphone module whether it may record.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : 1 if the microphone is on, otherwise 0
 */
int isMicOn(void)
{
    return micOn;
}

/*
 * FUNCTION            : turnOnSpeaker
 * DESCRIPTION         :
 *     Turns the microphone off and the speaker on, because both
 *     cannot be used at the same time.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void turnOnSpeaker(void)
{
    if (speakerOn)
    {
        return;
    }

    M5.Mic.end();

    micOn = 0;

    M5.Speaker.begin();

    M5.Speaker.setVolume(
        SPEAKER_VOLUME
    );

    speakerOn = 1;
}

/*
 * FUNCTION            : turnOnMic
 * DESCRIPTION         :
 *     Turns the speaker off and the microphone back on. If a clip
 *     from another device just played, the buffer is cleared first.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void turnOnMic(void)
{
    int16_t *audioData;

    M5.Speaker.end();

    speakerOn = 0;

    // Clear the played clip
    if (audioPlaying)
    {
        audioData = getMicBuffer();

        if (audioData != NULL)
        {
            memset(
                audioData,
                0,
                getMicBufferBytes()
            );
        }

        audioBytesReceived = 0;

        audioPlaying = 0;
    }

    M5.Mic.begin();

    micOn = 1;
}
