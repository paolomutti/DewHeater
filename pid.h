#pragma once

// Simple PID with conditional integration (anti-windup).
struct PID {
  float kp, ki, kd;
  float integral = 0.0f;
  float prevError = 0.0f;
  bool hasPrev = false;

  PID(float p, float i, float d) : kp(p), ki(i), kd(d) {}

  void reset() {
    integral = 0.0f;
    hasPrev = false;
  }

  float update(float setpoint, float input, float dt, float outMax) {
    float error = setpoint - input;
    float derivative = hasPrev ? (error - prevError) / dt : 0.0f;
    float output = kp * error + ki * integral + kd * derivative;
    // only integrate while the output is unsaturated
    if (output > 0.0f && output < outMax) {
      integral += error * dt;
    }
    prevError = error;
    hasPrev = true;
    if (output < 0.0f) output = 0.0f;
    if (output > outMax) output = outMax;
    return output;
  }
};
