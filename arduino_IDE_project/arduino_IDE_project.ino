#include "shared.h"
#include "controller_map.h"
#include "status_leds.h"
#include "telemetry.h"
#include "wifi_secrets.h"

bool g_peer_valid = false;
uint8_t g_peer_ip_0 = 0;
uint8_t g_peer_ip_1 = 0;
uint8_t g_peer_ip_2 = 0;
uint8_t g_peer_ip_3 = 0;

// -----------------------------------------------------------------------------
// Wi-Fi credentials
// Keep real credentials in wifi_secrets.h and do not commit that file.
// -----------------------------------------------------------------------------
const char* WIFI_SSID = SECRET_WIFI_SSID;
const char* WIFI_PASS = SECRET_WIFI_PASS;

// -----------------------------------------------------------------------------
// Global mode state
// -----------------------------------------------------------------------------
volatile Mode g_mode = MODE_DIAG;

static uint32_t lastModeDebounceMs = 0;
static bool lastAnyButtonPressed = false;

// -----------------------------------------------------------------------------
// Local helpers
// -----------------------------------------------------------------------------

static void update_mode_leds()
{
  // Blue = RC mode
  // Red  = AUTO mode
  // Green is managed separately by Wi-Fi status code.
  leds_set_rc(g_mode == MODE_RC);
  leds_set_auto(g_mode == MODE_AUTO);
}

static void enter_mode(Mode newMode)
{
  g_mode = newMode;
  update_mode_leds();

  switch (g_mode) {
    case MODE_DIAG:
      diag_init();
      break;

    case MODE_RC:
      motor_stop();
      break;

    case MODE_AUTO:
      auto_init();
      break;
  }
}

// -----------------------------------------------------------------------------
// Arduino setup / loop
// -----------------------------------------------------------------------------

void setup()
{
  Serial.begin(115200);
  delay(200);

  leds_init();
  update_mode_leds();

  rc_init();         // Wi-Fi + UDP controller input
  telemetry_init();  // Telemetry broadcaster

  enter_mode(MODE_DIAG);
}

void loop()
{
  // Keep networking and telemetry alive at all times.
  rc_tick();
  telemetry_update();

  // Mode changes are edge-triggered from the button bitmask only.
  // Trigger axes remain free for RC / diagnostic use.
  bool anyButtonPressed = (g_ctl.mask != 0);
  uint32_t now = millis();

  if (anyButtonPressed && !lastAnyButtonPressed && (now - lastModeDebounceMs) > 250) {
    lastModeDebounceMs = now;

    Mode nextMode;
    if (g_mode == MODE_DIAG) {
      nextMode = MODE_RC;
    } else if (g_mode == MODE_RC) {
      nextMode = MODE_AUTO;
    } else {
      nextMode = MODE_DIAG;
    }

    enter_mode(nextMode);
  }

  lastAnyButtonPressed = anyButtonPressed;

  switch (g_mode) {
    case MODE_DIAG:
      diag_tick();
      break;

    case MODE_RC:
      // RC driving is handled inside rc_tick() while MODE_RC is active.
      break;

    case MODE_AUTO:
      auto_tick();
      break;
  }

  leds_update();
}