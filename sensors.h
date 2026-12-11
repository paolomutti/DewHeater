#pragma once

#include <Arduino.h>

// BME280 + thermistor acquisition. Results are written to the shared
// state (state.h). Returns true if the BME280 was found.
bool sensorsInit();
void sensorsUpdate();

float computeDewPoint(float t, float rh); // Magnus formula
