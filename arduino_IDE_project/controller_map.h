#pragma once

#include <Arduino.h>

void motor_init();
void motor_stop();
void motor_drive_mix(float throttle, float steer);
void allStop();