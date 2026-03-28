#include "telemetry.h"
#include "shared.h"

#include <WiFiS3.h>
#include <WiFiUdp.h>

// -----------------------------------------------------------------------------
// Simple telemetry source
// Uses one encoder channel per wheel and sends:
// TEL,leftRPM,rightRPM,leftCount,rightCount,mode
// Prefer unicast to last known controller IP.
// Fall back to broadcast only if no peer known.
// -----------------------------------------------------------------------------

static constexpr uint8_t L_ENC_A = A0;
static constexpr uint8_t R_ENC_A = A2;

static constexpr float COUNTS_PER_REV = 50.0f;
static constexpr float RPM_ALPHA = 0.35f;

static constexpr uint16_t TELEMETRY_PORT = UDP_TELEM_PORT;
static constexpr uint32_t RPM_UPDATE_MS = 1000;
static constexpr uint32_t TELEMETRY_SEND_MS = 200;

static WiFiUDP telemetryUdp;

static int lastLeftEncoderState = HIGH;
static int lastRightEncoderState = HIGH;

static long leftCount = 0;
static long rightCount = 0;

static long lastLeftCount = 0;
static long lastRightCount = 0;

static float leftRpm = 0.0f;
static float rightRpm = 0.0f;

static uint32_t lastRateUpdateMs = 0;
static uint32_t lastSendMs = 0;
static uint32_t lastDebugMs = 0;

static IPAddress make_broadcast_ip()
{
  IPAddress localIp = WiFi.localIP();
  IPAddress subnetMask = WiFi.subnetMask();

  return IPAddress(
    static_cast<uint8_t>(localIp[0] | (~subnetMask[0])),
    static_cast<uint8_t>(localIp[1] | (~subnetMask[1])),
    static_cast<uint8_t>(localIp[2] | (~subnetMask[2])),
    static_cast<uint8_t>(localIp[3] | (~subnetMask[3]))
  );
}

static IPAddress make_peer_ip()
{
  return IPAddress(g_peer_ip_0, g_peer_ip_1, g_peer_ip_2, g_peer_ip_3);
}

void telemetry_init()
{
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

  uint32_t now = millis();
  lastRateUpdateMs = now;
  lastSendMs = now;
  lastDebugMs = now;

  telemetryUdp.begin(TELEMETRY_PORT);

  Serial.print("[TEL] Port ");
  Serial.println(TELEMETRY_PORT);

  Serial.print("[TEL] Fallback broadcast ");
  Serial.println(make_broadcast_ip());
}

void telemetry_update()
{
  int leftEncoderState = digitalRead(L_ENC_A);
  int rightEncoderState = digitalRead(R_ENC_A);

  if (lastLeftEncoderState == HIGH && leftEncoderState == LOW) {
    leftCount++;
  }

  if (lastRightEncoderState == HIGH && rightEncoderState == LOW) {
    rightCount++;
  }

  lastLeftEncoderState = leftEncoderState;
  lastRightEncoderState = rightEncoderState;

  uint32_t now = millis();

  if (now - lastRateUpdateMs >= RPM_UPDATE_MS) {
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

  if (now - lastSendMs < TELEMETRY_SEND_MS) {
    return;
  }

  lastSendMs = now;

  IPAddress destinationIp = g_peer_valid ? make_peer_ip() : make_broadcast_ip();

  char message[96];
  snprintf(
    message,
    sizeof(message),
    "TEL,%.2f,%.2f,%ld,%ld,%d",
    leftRpm,
    rightRpm,
    leftCount,
    rightCount,
    static_cast<int>(g_mode)
  );

  telemetryUdp.beginPacket(destinationIp, TELEMETRY_PORT);
  telemetryUdp.write(reinterpret_cast<const uint8_t*>(message), strlen(message));
  telemetryUdp.endPacket();

  if (now - lastDebugMs >= 1000) {
    lastDebugMs = now;

    Serial.print("[TEL] to ");
    Serial.print(destinationIp);
    Serial.print(" -> ");
    Serial.println(message);
  }
}