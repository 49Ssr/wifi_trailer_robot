#include "shared.h"

// -----------------------------------------------------------------------------
// Simple encoder diagnostic mode
// Counts one channel per wheel and estimates RPM over a longer time window.
// -----------------------------------------------------------------------------

static constexpr uint8_t L_ENC_A = A0;
static constexpr uint8_t R_ENC_A = A2;

static int lastLeftEncoderState = HIGH;
static int lastRightEncoderState = HIGH;

static long leftCount = 0;
static long rightCount = 0;

static long lastLeftCount = 0;
static long lastRightCount = 0;

static uint32_t lastPrintMs = 0;
static uint32_t lastRateUpdateMs = 0;

static float leftRpm = 0.0f;
static float rightRpm = 0.0f;

// Keep this matched to the value currently used by the project.
// The code behaviour is intentionally preserved here.
static constexpr float COUNTS_PER_REV = 50.0f;
static constexpr float RPM_ALPHA = 0.35f;

void diag_init()
{
  Serial.println("[DIAG] Simple encoder pulse test");

  motor_stop();

  pinMode(L_ENC_A, INPUT_PULLUP);
  pinMode(R_ENC_A, INPUT_PULLUP);

  lastLeftEncoderState = digitalRead(L_ENC_A);
  lastRightEncoderState = digitalRead(R_ENC_A);

  leftCount = 0;
  rightCount = 0;
  lastLeftCount = 0;
  lastRightCount = 0;

  leftRpm = 0.0f;
  rightRpm = 0.0f;

  lastPrintMs = millis();
  lastRateUpdateMs = millis();
}

void diag_tick()
{
  motor_stop();

  int leftEncoderState = digitalRead(L_ENC_A);
  int rightEncoderState = digitalRead(R_ENC_A);

  // Count falling edges only.
  if (lastLeftEncoderState == HIGH && leftEncoderState == LOW) {
    leftCount++;
  }

  if (lastRightEncoderState == HIGH && rightEncoderState == LOW) {
    rightCount++;
  }

  lastLeftEncoderState = leftEncoderState;
  lastRightEncoderState = rightEncoderState;

  uint32_t now = millis();

  // A longer measurement window gives more stable low-speed RPM estimates.
  if (now - lastRateUpdateMs >= 1000) {
    long leftDeltaCounts = leftCount - lastLeftCount;
    long rightDeltaCounts = rightCount - lastRightCount;

    float dtSeconds = (now - lastRateUpdateMs) / 1000.0f;

    float newLeftRpm = 0.0f;
    float newRightRpm = 0.0f;

    if (dtSeconds > 0.0f) {
      newLeftRpm = (static_cast<float>(leftDeltaCounts) / COUNTS_PER_REV) * (60.0f / dtSeconds);
      newRightRpm = (static_cast<float>(rightDeltaCounts) / COUNTS_PER_REV) * (60.0f / dtSeconds);
    }

    leftRpm = RPM_ALPHA * newLeftRpm + (1.0f - RPM_ALPHA) * leftRpm;
    rightRpm = RPM_ALPHA * newRightRpm + (1.0f - RPM_ALPHA) * rightRpm;

    lastLeftCount = leftCount;
    lastRightCount = rightCount;
    lastRateUpdateMs = now;
  }

  if (now - lastPrintMs < 150) {
    return;
  }

  lastPrintMs = now;

  Serial.print("[DIAG] L=");
  Serial.print(leftCount);
  Serial.print("  R=");
  Serial.print(rightCount);
  Serial.print(" | Lrpm~=");
  Serial.print(leftRpm, 2);
  Serial.print("  Rrpm~=");
  Serial.println(rightRpm, 2);
}