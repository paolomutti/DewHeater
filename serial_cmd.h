#pragma once

// Serial command interface (115200 baud).
void serialInit();
void handleSerial(); // call from loop()
void printParams();  // dump current parameters
