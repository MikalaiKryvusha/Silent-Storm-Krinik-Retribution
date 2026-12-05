#pragma once

#include <array>

namespace kr {

// Platform-independent state for the first browser vertical slice.
// [TESTED: 2026-12-05 · native and headed WebGPU input · testcases/reports/2026-12-05_browser_input.md]
struct PrototypeState {
  int width = 0;
  int height = 0;
  float pointerX = 0.0F;
  float pointerY = 0.0F;
  unsigned pointerCount = 0;
  double wheelDeltaY = 0.0;
  unsigned wheelDeltaMode = 0;
  unsigned wheelCount = 0;
  double pinchFactor = 1.0;
  unsigned pinchCount = 0;
};

PrototypeState makePrototypeState(int width, int height);
void setViewport(PrototypeState& state, int width, int height);
void registerPointer(PrototypeState& state, float x, float y);
void registerWheel(PrototypeState& state, double deltaY, unsigned deltaMode);
void registerPinch(PrototypeState& state, double factor);
std::array<float, 4> clearColor(const PrototypeState& state);

}  // namespace kr
