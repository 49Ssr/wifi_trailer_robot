#include "controller_map.h"
#include "shared.h"

#include <math.h>

// -----------------------------------------------------------------------------
// Helper functions
// -----------------------------------------------------------------------------

static inline float clamp_float(float value, float minValue, float maxValue)
{
  if (value < minValue) return minValue;
  if (value > maxValue) return maxValue;
  return value;
}

static inline float apply_deadzone(float value, float deadzoneSize)
{
  if (fabsf(value) < deadzoneSize) {
    return 0.0f;
  }

  // Once the stick leaves the deadzone, rescale the remaining range so
  // control still feels smooth instead of jumping abruptly.
  float scaled = (fabsf(value) - deadzoneSize) / (1.0f - deadzoneSize);
  return (value < 0.0f) ? -scaled : scaled;
}

static inline int normalized_to_pwm(float value)
{
  const int maxPwm = 230;
  const int minPwm = 45;

  value = clamp_float(value, -1.0f, 1.0f);

  int pwm = static_cast<int>(fabsf(value) * maxPwm + 0.5f);
  if (pwm > 0 && pwm < minPwm) {
    pwm = minPwm;
  }

  return (value >= 0.0f) ? pwm : -pwm;
}

static inline void apply_signed_motor_pwm(int leftPwm, int rightPwm)
{
  leftPwm = constrain(leftPwm, -255, 255);
  rightPwm = constrain(rightPwm, -255, 255);

  // Left motor
  if (leftPwm == 0) {
    analogWrite(PIN_L_FW, 0);
    analogWrite(PIN_L_RV, 0);
  } else if (leftPwm > 0) {
    analogWrite(PIN_L_RV, 0);
    analogWrite(PIN_L_FW, leftPwm);
  } else {
    analogWrite(PIN_L_FW, 0);
    analogWrite(PIN_L_RV, -leftPwm);
  }

  // Right motor
  if (rightPwm == 0) {
    analogWrite(PIN_R_FW, 0);
    analogWrite(PIN_R_RV, 0);
  } else if (rightPwm > 0) {
    analogWrite(PIN_R_RV, 0);
    analogWrite(PIN_R_FW, rightPwm);
  } else {
    analogWrite(PIN_R_FW, 0);
    analogWrite(PIN_R_RV, -rightPwm);
  }
}

// -----------------------------------------------------------------------------
// Public motor API
// -----------------------------------------------------------------------------

void motor_init()
{
  pinMode(PIN_L_FW, OUTPUT);
  pinMode(PIN_L_RV, OUTPUT);
  pinMode(PIN_R_FW, OUTPUT);
  pinMode(PIN_R_RV, OUTPUT);

  motor_stop();
}

void motor_stop()
{
  analogWrite(PIN_L_FW, 0);
  analogWrite(PIN_L_RV, 0);
  analogWrite(PIN_R_FW, 0);
  analogWrite(PIN_R_RV, 0);
}

void motor_drive_mix(float throttle, float steer)
{
  throttle = apply_deadzone(throttle, 0.08f);
  steer = apply_deadzone(steer, 0.08f);

  // Standard differential drive mix:
  // left  = throttle + steer
  // right = throttle - steer
  float leftCommand = clamp_float(throttle + steer, -1.0f, 1.0f);
  float rightCommand = clamp_float(throttle - steer, -1.0f, 1.0f);

  // Keep the global cap here so all modes behave consistently.
  float speedCap = clamp_float(MOTOR_SPEED_CAP, 0.0f, 1.0f);
  leftCommand *= speedCap;
  rightCommand *= speedCap;

  apply_signed_motor_pwm(
    normalized_to_pwm(leftCommand),
    normalized_to_pwm(rightCommand)
  );
}

void allStop()
{
  motor_stop();
}