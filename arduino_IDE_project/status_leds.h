#pragma once

void leds_init();
void leds_set_rc(bool on);
void leds_set_auto(bool on);
void leds_set_wifi_connected(bool connected);
void leds_set_wifi_booting(bool booting);
void leds_update();