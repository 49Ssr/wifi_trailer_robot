#include "status_leds.h"

#include <Arduino.h>

// -----------------------------------------------------------------------------
// Shift register pin mapping
// -----------------------------------------------------------------------------
static constexpr uint8_t SR_DATA_PIN  = 8;
static constexpr uint8_t SR_CLOCK_PIN = 12;
static constexpr uint8_t SR_LATCH_PIN = 13;

// Bit positions used by the shift register outputs.
static constexpr uint8_t BIT_RED   = 0;
static constexpr uint8_t BIT_GREEN = 1;
static constexpr uint8_t BIT_BLUE  = 2;

static uint8_t ledState = 0;
static bool wifiBooting = false;
static bool blinkState = false;
static uint32_t lastBlinkMs = 0;

static void shift_register_write(uint8_t value)
{
  digitalWrite(SR_LATCH_PIN, LOW);
  shiftOut(SR_DATA_PIN, SR_CLOCK_PIN, MSBFIRST, value);
  digitalWrite(SR_LATCH_PIN, HIGH);
}

static void set_bit(uint8_t bitIndex, bool enabled)
{
  if (enabled) {
    ledState |= (1 << bitIndex);
  } else {
    ledState &= ~(1 << bitIndex);
  }

  shift_register_write(ledState);
}

void leds_init()
{
  pinMode(SR_DATA_PIN, OUTPUT);
  pinMode(SR_CLOCK_PIN, OUTPUT);
  pinMode(SR_LATCH_PIN, OUTPUT);

  shift_register_write(0);

  // Brief power-on LED test.
  shift_register_write((1 << BIT_RED) | (1 << BIT_GREEN) | (1 << BIT_BLUE));
  delay(250);
  shift_register_write(0);
  delay(150);

  lastBlinkMs = millis();
}

void leds_set_rc(bool on)
{
  set_bit(BIT_BLUE, on);
}

void leds_set_auto(bool on)
{
  set_bit(BIT_RED, on);
}

void leds_set_wifi_connected(bool connected)
{
  wifiBooting = false;
  set_bit(BIT_GREEN, connected);
}

void leds_set_wifi_booting(bool booting)
{
  wifiBooting = booting;
}

void leds_update()
{
  if (!wifiBooting) {
    return;
  }

  if (millis() - lastBlinkMs > 300) {
    lastBlinkMs = millis();
    blinkState = !blinkState;
    set_bit(BIT_GREEN, blinkState);
  }
}