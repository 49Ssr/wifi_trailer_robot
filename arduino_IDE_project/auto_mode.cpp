#include "shared.h"
#include "controller_map.h"

// -----------------------------------------------------------------------------
// Line sensor pinout
// -----------------------------------------------------------------------------
static constexpr uint8_t S_LEFT  = 7;
static constexpr uint8_t S_MID   = 4;
static constexpr uint8_t S_RIGHT = 2;

static constexpr bool LINE_IS_LOW = true;

// -----------------------------------------------------------------------------
// Drive tuning
// -----------------------------------------------------------------------------
static constexpr float THROTTLE_FWD = 0.5f;
static constexpr float STEER_STRONG = 0.75f;
static constexpr float STEER_SOFT = 0.5f;
static constexpr float SEARCH_THROTTLE = 0.5f;
static constexpr float SEARCH_STEER = 0.5f;

// Last known correction direction.
// Used when the line is lost so the robot continues searching sensibly.
static int8_t lastSearchDirection = +1;

static bool sensor_detects_line(int sensorValue)
{
  return LINE_IS_LOW ? (sensorValue == LOW) : (sensorValue == HIGH);
}

void auto_init()
{
  Serial.println("\n[AUTO] Initialising");

  pinMode(S_LEFT, INPUT_PULLUP);
  pinMode(S_MID, INPUT_PULLUP);
  pinMode(S_RIGHT, INPUT_PULLUP);

  motor_init();
  motor_stop();
}

void auto_tick()
{
  bool leftDetected = sensor_detects_line(digitalRead(S_LEFT));
  bool midDetected = sensor_detects_line(digitalRead(S_MID));
  bool rightDetected = sensor_detects_line(digitalRead(S_RIGHT));

  if (!midDetected && leftDetected && rightDetected) {
    motor_drive_mix(THROTTLE_FWD, 0.25f);
    return;
  }
  else if (leftDetected && !rightDetected) {
    lastSearchDirection = -1;
    motor_drive_mix(THROTTLE_FWD, -STEER_STRONG);
    return;
  }
  else if (rightDetected && !leftDetected) {
    lastSearchDirection = +1;
    motor_drive_mix(THROTTLE_FWD, +STEER_STRONG);
    return;
  }
  else if (leftDetected && midDetected && !rightDetected) {
    lastSearchDirection = -1;
    motor_drive_mix(THROTTLE_FWD, -STEER_SOFT);
    return;
  }
  else if (rightDetected && midDetected && !leftDetected) {
    lastSearchDirection = +1;
    motor_drive_mix(THROTTLE_FWD, +STEER_SOFT);
    return;
  }
  else if (rightDetected && midDetected && leftDetected) {
    motor_drive_mix(
      SEARCH_THROTTLE,
      (lastSearchDirection > 0) ? +SEARCH_STEER : -SEARCH_STEER
    );
  }
}