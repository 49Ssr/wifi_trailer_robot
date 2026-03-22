#pragma once

#include <Arduino.h>
#include <stdint.h>

// -----------------------------------------------------------------------------
// Motor driver pins
// -----------------------------------------------------------------------------
inline constexpr uint8_t PIN_R_FW = 9;
inline constexpr uint8_t PIN_R_RV = 6;
inline constexpr uint8_t PIN_L_FW = 3;
inline constexpr uint8_t PIN_L_RV = 5;

// -----------------------------------------------------------------------------
// Shared motor speed cap
// Applied centrally so every caller gets the same top speed limit.
// -----------------------------------------------------------------------------
inline constexpr float MOTOR_SPEED_CAP = 0.5f;

// -----------------------------------------------------------------------------
// UDP settings
// -----------------------------------------------------------------------------
inline constexpr uint16_t UDP_LOCAL_PORT = 4210;
inline constexpr uint16_t UDP_TELEM_PORT = 4211;
inline constexpr uint32_t FAILSAFE_MS = 300;

// -----------------------------------------------------------------------------
// Wi-Fi credentials
// Defined in the main .ino file using values from wifi_secrets.h
// -----------------------------------------------------------------------------
extern const char* WIFI_SSID;
extern const char* WIFI_PASS;

// -----------------------------------------------------------------------------
// Latest controller packet state
// -----------------------------------------------------------------------------
struct ControllerState {
  float lx = 0.0f;
  float ly = 0.0f;
  float rx = 0.0f;
  float ry = 0.0f;
  float l2 = 0.0f;
  float r2 = 0.0f;

  uint32_t mask = 0;
  bool valid = false;
  uint32_t lastPacketMs = 0;
};

extern ControllerState g_ctl;

// -----------------------------------------------------------------------------
// Robot mode
// -----------------------------------------------------------------------------
enum Mode : uint8_t {
  MODE_DIAG = 0,
  MODE_RC = 1,
  MODE_AUTO = 2
};

extern volatile Mode g_mode;

// -----------------------------------------------------------------------------
// Last known controller host endpoint
// Present for shared network state / future extension.
// -----------------------------------------------------------------------------
extern bool g_peer_valid;
extern uint8_t g_peer_ip_0;
extern uint8_t g_peer_ip_1;
extern uint8_t g_peer_ip_2;
extern uint8_t g_peer_ip_3;

// -----------------------------------------------------------------------------
// Motor control
// -----------------------------------------------------------------------------
void motor_init();
void motor_stop();
void motor_drive_mix(float throttle, float steer);
void allStop();

// -----------------------------------------------------------------------------
// Mode entry points
// -----------------------------------------------------------------------------
void rc_init();
void rc_tick();

void diag_init();
void diag_tick();

void auto_init();
void auto_tick();