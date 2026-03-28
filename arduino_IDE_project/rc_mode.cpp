#include "shared.h"
#include "controller_map.h"
#include "status_leds.h"

#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <Servo.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// -----------------------------------------------------------------------------
// Global controller state
// -----------------------------------------------------------------------------
ControllerState g_ctl;

// -----------------------------------------------------------------------------
// Local RC networking state
// -----------------------------------------------------------------------------
static WiFiUDP udp;
static char packetBuffer[256];

// -----------------------------------------------------------------------------
// Lift servo configuration
// -----------------------------------------------------------------------------
static Servo liftServo;
static constexpr uint8_t SERVO_PIN = 10;

static constexpr int SERVO_US_MIN = 750;
static constexpr int SERVO_US_MAX = 2250;
static constexpr int SERVO_US_MID = 1500;

static int servoPulseUs = SERVO_US_MID;

static uint32_t lastServoUpdateMs = 0;
static constexpr uint32_t SERVO_UPDATE_MS = 20;
static constexpr int SERVO_STEP_US = 8;

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------

static const char* wifi_status_name(int status)
{
  switch (status) {
    case WL_IDLE_STATUS:     return "IDLE";
    case WL_NO_SSID_AVAIL:   return "NO_SSID";
    case WL_SCAN_COMPLETED:  return "SCAN_DONE";
    case WL_CONNECTED:       return "CONNECTED";
    case WL_CONNECT_FAILED:  return "CONNECT_FAILED";
    case WL_CONNECTION_LOST: return "CONNECTION_LOST";
    case WL_DISCONNECTED:    return "DISCONNECTED";
    default:                 return "UNKNOWN";
  }
}

static void wifi_connect_blocking()
{
  leds_set_wifi_booting(true);

  Serial.println("\n[WiFi] Resetting connection state");
  WiFi.disconnect();
  delay(800);

  Serial.print("[WiFi] SSID: ");
  Serial.println(WIFI_SSID);

  while (true) {
    int beginStatus = WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.print("[WiFi] begin() -> ");
    Serial.print(beginStatus);
    Serial.print(" (");
    Serial.print(wifi_status_name(beginStatus));
    Serial.println(")");

    for (int attempt = 0; attempt < 40; ++attempt) {
      int status = WiFi.status();
      IPAddress localIp = WiFi.localIP();

      Serial.print(".");

      if (status == WL_CONNECTED && localIp != IPAddress(0, 0, 0, 0)) {
        Serial.println("\n[WiFi] Connected and received IP");
        leds_set_wifi_connected(true);

        Serial.print("[WiFi] IP: ");
        Serial.println(localIp);

        Serial.print("[WiFi] MASK: ");
        Serial.println(WiFi.subnetMask());
        return;
      }

      leds_update();
      delay(500);
    }

    Serial.println("\n[WiFi] Retrying...");
    Serial.print("[WiFi] status=");
    Serial.print(WiFi.status());
    Serial.print(" (");
    Serial.print(wifi_status_name(WiFi.status()));
    Serial.print(") IP=");
    Serial.println(WiFi.localIP());

    delay(1500);
  }
}

// Expected packet format:
// lx,ly,rx,ry,l2,r2,mask
static bool parse_controller_csv(const char* csv, ControllerState& outState)
{
  char temp[128];
  size_t length = strlen(csv);

  if (length == 0 || length >= sizeof(temp)) {
    return false;
  }

  memcpy(temp, csv, length + 1);

  char* savePtr = nullptr;

  char* token = strtok_r(temp, ",", &savePtr);
  if (!token) return false;
  float lx = strtof(token, nullptr);

  token = strtok_r(nullptr, ",", &savePtr);
  if (!token) return false;
  float ly = strtof(token, nullptr);

  token = strtok_r(nullptr, ",", &savePtr);
  if (!token) return false;
  float rx = strtof(token, nullptr);

  token = strtok_r(nullptr, ",", &savePtr);
  if (!token) return false;
  float ry = strtof(token, nullptr);

  token = strtok_r(nullptr, ",", &savePtr);
  if (!token) return false;
  float l2 = strtof(token, nullptr);

  token = strtok_r(nullptr, ",", &savePtr);
  if (!token) return false;
  float r2 = strtof(token, nullptr);

  token = strtok_r(nullptr, ",", &savePtr);
  if (!token) return false;
  uint32_t mask = static_cast<uint32_t>(strtoul(token, nullptr, 10));

  auto clamp_unit = [](float value) {
    if (value < -1.0f) return -1.0f;
    if (value >  1.0f) return  1.0f;
    return value;
  };

  outState.lx = clamp_unit(lx);
  outState.ly = clamp_unit(ly);
  outState.rx = clamp_unit(rx);
  outState.ry = clamp_unit(ry);

  // Triggers may arrive as either 0..1 or -1..1.
  if (l2 < 0.0f) l2 = (l2 * 0.5f) + 0.5f;
  if (r2 < 0.0f) r2 = (r2 * 0.5f) + 0.5f;

  if (l2 < 0.0f) l2 = 0.0f;
  if (l2 > 1.0f) l2 = 1.0f;
  if (r2 < 0.0f) r2 = 0.0f;
  if (r2 > 1.0f) r2 = 1.0f;

  outState.l2 = l2;
  outState.r2 = r2;
  outState.mask = mask;
  outState.valid = true;
  outState.lastPacketMs = millis();

  return true;
}

static void reply_to_discovery(IPAddress remoteIp, uint16_t remotePort)
{
  IPAddress localIp = WiFi.localIP();
  char response[64];

  snprintf(
    response,
    sizeof(response),
    "UNO_R4 %u.%u.%u.%u %u",
    localIp[0], localIp[1], localIp[2], localIp[3],
    UDP_LOCAL_PORT
  );

  udp.beginPacket(remoteIp, remotePort);
  udp.write(reinterpret_cast<const uint8_t*>(response), strlen(response));
  udp.endPacket();
}

// -----------------------------------------------------------------------------
// RC mode public API
// -----------------------------------------------------------------------------

void rc_init()
{
  Serial.println("\n[RC] Initialising");
  leds_set_wifi_booting(true);

  motor_init();
  motor_stop();

  wifi_connect_blocking();

  udp.begin(UDP_LOCAL_PORT);
  Serial.print("[RC] UDP listen port: ");
  Serial.println(UDP_LOCAL_PORT);

  liftServo.attach(SERVO_PIN, SERVO_US_MIN, SERVO_US_MAX);
  liftServo.writeMicroseconds(servoPulseUs);

  g_ctl.valid = false;
  g_ctl.lastPacketMs = millis();

  // Reset remembered controller host on boot/init.
  g_peer_valid = false;
  g_peer_ip_0 = 0;
  g_peer_ip_1 = 0;
  g_peer_ip_2 = 0;
  g_peer_ip_3 = 0;

  lastServoUpdateMs = millis();

  Serial.print("[RC] Servo on D");
  Serial.print(SERVO_PIN);
  Serial.print(" @ ");
  Serial.println(servoPulseUs);
}

void rc_tick()
{
  uint32_t now = millis();

  if (g_mode == MODE_RC) {
    if (!g_ctl.valid || (now - g_ctl.lastPacketMs) > FAILSAFE_MS) {
      motor_stop();
    }
  }

  int packetSize = udp.parsePacket();
  if (packetSize <= 0) {
    return;
  }

  IPAddress remoteIp = udp.remoteIP();
  uint16_t remotePort = udp.remotePort();

  int bytesRead = udp.read(reinterpret_cast<uint8_t*>(packetBuffer), sizeof(packetBuffer) - 1);
  if (bytesRead <= 0) {
    return;
  }

  packetBuffer[bytesRead] = '\0';

  if (strncmp(packetBuffer, "WHO", 3) == 0) {
    reply_to_discovery(remoteIp, remotePort);
    return;
  }

  ControllerState parsedState = g_ctl;
  if (!parse_controller_csv(packetBuffer, parsedState)) {
    return;
  }

  g_ctl = parsedState;

  // Remember the last controller host that sent a valid control packet.
  // Telemetry can unicast back to this PC instead of relying on broadcast.
  g_peer_valid = true;
  g_peer_ip_0 = remoteIp[0];
  g_peer_ip_1 = remoteIp[1];
  g_peer_ip_2 = remoteIp[2];
  g_peer_ip_3 = remoteIp[3];

  if (g_mode == MODE_RC) {
    float throttle = g_ctl.r2 - g_ctl.l2;
    float steer = g_ctl.lx;

    motor_drive_mix(throttle, steer);

    // The right stick Y axis changes servo speed, not direct position.
    if (now - lastServoUpdateMs >= SERVO_UPDATE_MS) {
      lastServoUpdateMs = now;

      float stickValue = g_ctl.ry;

      // If servo direction feels reversed, invert stickValue here.
      // stickValue = -stickValue;

      if (fabs(stickValue) > 0.15f) {
        int stepSize = static_cast<int>(fabs(stickValue) * SERVO_STEP_US);
        if (stepSize < 1) {
          stepSize = 1;
        }

        if (stickValue < 0.0f) {
          servoPulseUs += stepSize;
        } else {
          servoPulseUs -= stepSize;
        }

        servoPulseUs = constrain(servoPulseUs, SERVO_US_MIN, SERVO_US_MAX);
        liftServo.writeMicroseconds(servoPulseUs);
      }
    }

    static uint32_t lastDebugMs = 0;
    if (now - lastDebugMs > 250) {
      lastDebugMs = now;

      Serial.print("[RC] from ");
      Serial.print(remoteIp);
      Serial.print(" thr=");
      Serial.print(throttle, 3);
      Serial.print(" st=");
      Serial.print(steer, 3);
      Serial.print(" ry=");
      Serial.print(g_ctl.ry, 3);
      Serial.print(" servoUs=");
      Serial.print(servoPulseUs);
      Serial.print(" peer=");
      Serial.print(g_peer_ip_0); Serial.print(".");
      Serial.print(g_peer_ip_1); Serial.print(".");
      Serial.print(g_peer_ip_2); Serial.print(".");
      Serial.println(g_peer_ip_3);
    }
  }
}