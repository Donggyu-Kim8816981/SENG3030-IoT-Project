/*
 * FILE                 : mic_manager.cpp
 * PROJECT              : SENG3030 - Project Prototype
 * PROGRAMMERS          : Ritik Vyas, Che-Ping Chien,
 *                        Ngoc Hai Nguyen, Donggyu Kim
 * FIRST VERSION        : 2026-12-08
 * DESCRIPTION          :
 *     This file records the microphone into a ring buffer and, when
 *     the front (M5) button is clicked, sends the latest clip on
 *     SENG3030/Friday/<device>/mic/bytes followed by
 *     "numbytes: nnnn" on .../mic/meta.
 *     Recording and sending come from Che-Ping's data acquisition
 *     code (main_marcus.cpp); the buffer size, piece size and the
 *     pause between pieces come from Ritik's code (main_ritik.cpp).
 *     The ring buffer is also used by the audio manager to hold clips
 *     received from other devices, so only one audio buffer is needed.
 */
#include <M5Unified.h>

#include <stdio.h>
#include <string.h>
#include <string>

#include "mic_manager.h"
#include "audio_manager.h"
#include "mqtt_manager.h"
#include "secrets.h"

//-------------audio variable----------------------------
// ring buffer of 200 slots x 240 samples (Ritik's sizes)
static constexpr const size_t record_number = 200;
static constexpr const size_t record_length = 240;
static constexpr const size_t record_size = record_number * record_length;
static constexpr const size_t record_samplerate = 44100;
static size_t rec_record_idx = 2;
static int16_t *rec_data = NULL;
static bool is_recording = true;

// a clip is sent in pieces of 20 slots (9600 bytes)
static constexpr const size_t micPieceSlots = 20;
// the server only takes about 10 messages a second from each device
static constexpr const unsigned long micPieceDelay = 100;
static int micSending = 0;
//-------------------------------------------------------

static const std::string mqtt_base =
    std::string(MQTT_TOPIC_ROOT) + "/" + MQTT_USERNAME + "/";
static const std::string mqtt_mic_bytes = mqtt_base + "mic/bytes";
static const std::string mqtt_mic_meta = mqtt_base + "mic/meta";
static char mqtt_buffer[40];

static void recordAudio(void);

static void publishAudio(void);

/*
 * FUNCTION            : setupMic
 * DESCRIPTION         :
 *     Allocates the ring buffer used for recording and turns the
 *     microphone on. The microphone and speaker cannot be used at
 *     the same time, so the audio manager switches between them.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void setupMic(void)
{
  // memory allocated for recording data
  rec_data = (int16_t *)heap_caps_malloc(record_size * sizeof(int16_t), MALLOC_CAP_8BIT);
  if (rec_data == NULL)
  {
    Serial.println("Failed to allocate microphone memory");
    return;
  }
  memset(rec_data, 0, record_size * sizeof(int16_t));

  /// Since the microphone and speaker cannot be used at the same time,
  /// turn off the speaker here.
  turnOnMic();
}

/*
 * FUNCTION            : updateMic
 * DESCRIPTION         :
 *     Runs every loop: keeps recording into the ring buffer and sends
 *     the latest clip when the front (M5) button is clicked.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
void updateMic(void)
{
  if (rec_data == NULL)
  {
    return;
  }

  if (is_recording == true)
  {
    recordAudio();
  }

  if (M5.BtnA.wasClicked())
  {
    // the ring buffer is holding a clip from someone else right now
    if (isAudioBusy())
    {
      Serial.println("Still busy with an incoming clip");
      return;
    }

    is_recording = false;
    Serial.println("Uploading audio=======================================================================");
    publishAudio();
    is_recording = true;
    Serial.println("Uploaded audio========================================================================");
  }
}

/*
 * FUNCTION            : isMicSending
 * DESCRIPTION         :
 *     Tells other modules whether a clip is being sent right now,
 *     so sensor data can wait until it is finished.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int : 1 while a clip is being sent, otherwise 0
 */
int isMicSending(void)
{
  return micSending;
}

/*
 * FUNCTION            : getMicBuffer
 * DESCRIPTION         :
 *     Gives the audio manager the ring buffer so a received clip can
 *     be stored in it while the microphone is off.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     int16_t * : start of the ring buffer, or NULL if not allocated
 */
int16_t *getMicBuffer(void)
{
  return rec_data;
}

/*
 * FUNCTION            : getMicBufferBytes
 * DESCRIPTION         :
 *     Gives the size of the ring buffer in bytes.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     size_t : size of the ring buffer in bytes
 */
size_t getMicBufferBytes(void)
{
  return record_size * sizeof(int16_t);
}

/*
 * FUNCTION            : getMicSampleRate
 * DESCRIPTION         :
 *     Gives the sample rate used to record and play clips.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     uint32_t : samples per second
 */
uint32_t getMicSampleRate(void)
{
  return record_samplerate;
}

/*
 * FUNCTION            : recordAudio
 * DESCRIPTION         :
 *     Records the next slot of the ring buffer while the microphone
 *     is on, then moves to the next slot (back to the start after the
 *     last one), so the buffer always holds the latest clip.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void recordAudio(void)
{
  // the mic is off while the speaker is on or a clip is coming in
  if (!isMicOn())
  {
    return;
  }

  if (M5.Mic.isEnabled())
  {
    auto data = &rec_data[rec_record_idx * record_length];
    if (M5.Mic.record(data, record_length, record_samplerate))
    {
      // Circular buffer refresh, the reason is if click button A, device will replay, but rather than replay all the recording,
      // just the piece of voice inside the buffer
      if (++rec_record_idx >= record_number)
      {
        rec_record_idx = 0;
      }
    }
  }
}

/*
 * FUNCTION            : publishAudio
 * DESCRIPTION         :
 *     Sends the recorded clip to the MQTT server in pieces of 20
 *     slots, oldest sound first, waiting 100 ms between pieces to
 *     stay under the server's message limit. After the last piece
 *     the number of bytes sent is published on mic/meta, so a
 *     receiver knows the clip is complete.
 * PARAMETERS          :
 *     None
 * RETURNS             :
 *     void
 */
static void publishAudio(void)
{
  size_t sendSlot;
  size_t slotsSent;
  size_t slots;
  size_t pieceBytes;
  int bytesSent;

  micSending = 1;

  // the oldest sound is in the slot that would be recorded next, so start there
  sendSlot = rec_record_idx;
  slotsSent = 0;
  bytesSent = 0;

  while (slotsSent < record_number)
  {
    // wait between pieces (not before the first one)
    if (slotsSent > 0)
    {
      delay(micPieceDelay);
    }

    // a piece is 20 slots but it stops at the end of the ring buffer and at the last slot of the clip
    slots = micPieceSlots;
    if (sendSlot + slots > record_number)
    {
      slots = record_number - sendSlot;
    }
    if (slotsSent + slots > record_number)
    {
      slots = record_number - slotsSent;
    }

    pieceBytes = slots * record_length * sizeof(int16_t);
    if (publishMqttBytes(mqtt_mic_bytes.c_str(), (const uint8_t *)&rec_data[sendSlot * record_length], pieceBytes))
    {
      bytesSent = bytesSent + pieceBytes;
    }
    else
    {
      Serial.println("Failed to send a piece of audio");
    }

    // move to the next piece and after the last slot go back to the first one
    slotsSent = slotsSent + slots;
    sendSlot = sendSlot + slots;
    if (sendSlot >= record_number)
    {
      sendSlot = 0;
    }
  }

  // print numbytes data, after the last piece so the clip is complete
  delay(micPieceDelay);
  sprintf(mqtt_buffer, "numbytes: %d", bytesSent);
  publishMqttText(mqtt_mic_meta.c_str(), mqtt_buffer);
  Serial.println(mqtt_buffer);

  micSending = 0;
}
