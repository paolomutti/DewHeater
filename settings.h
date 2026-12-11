#pragma once

// EEPROM-persisted runtime parameters.
// Returns true if valid saved settings were found and applied.
bool loadSettings();
void saveSettings();
void loadDefaults(); // restore config.h defaults into RAM (not saved)
