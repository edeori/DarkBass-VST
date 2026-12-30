#pragma once
#include "Weights.hpp"
#include <moth/Smoothing.hpp>
#include <moth/Voice.hpp>

#define MOTH_PEDAL_CHOICES
#define MOTH_PEDAL_LAYOUT "Pedal.hpp"
namespace pedal {
constexpr int width = 936, height = 768;
struct Target {
  double x, y, w, h;
};
constexpr Target at(double x, double y, double w = 160, double h = 160) {
  return {.75 * x, .75 * y, .75 * w, .75 * h};
}
constexpr Target targets[]{
    at(240, 241),           at(496, 241),           at(750, 241),
    at(1008, 241),          at(240, 486),           at(496, 486),
    at(750, 486),           at(1008, 486),          at(365, 388, 76, 80),
    at(879, 388, 76, 80),   at(496, 682, 68, 72),   at(750, 682, 68, 72),
    at(227, 749, 220, 218), at(1018, 749, 220, 218)};
// All three labels use the same rectangles for drawing and hit testing.
constexpr Target choice(int i, int k) {
  double step = i < 10 ? 56 : 68;
  return at(targets[i].x / .75 + (k - 1) * step, i < 10 ? 331 : 743,
            step, 36);
}
constexpr const char *low[]{"250 Hz", "500 Hz", "1 kHz"};
constexpr const char *high[]{"750 Hz", "1.5 kHz", "3 kHz"};
constexpr const char *tone[]{"Cut", "Flat", "Boost"};
} // namespace pedal
inline constexpr moth::Control controls[] = {
    {"Drive", .5f, 0, {}, "", 0, 48},
    {"Character", .4f},
    {"Blend", .85f},
    {"Level", .5f, 0, {}, "dB", -24, 24},
    {"Bass", .5f, 0, {}, "dB", -12, 12},
    {"Lo Mid", .5f, 0, {}, "dB", -12, 12},
    {"Hi Mid", .5f, 0, {}, "dB", -12, 12},
    {"Treble", .5f, 0, {}, "dB", -12, 12},
    {"Low Mid Frequency", .5f, 2, pedal::low},
    {"High Mid Frequency", .5f, 2, pedal::high},
    {"Attack", .5f, 2, pedal::tone},
    {"Grunt", .5f, 2, pedal::tone},
    {"Distortion", 1, 1}};
namespace db {
constexpr int count = 16, taps = 256, units = 24, memory = 48;
static_assert(std::size(hidden) == units * memory &&
              std::size(output) == units * count &&
              std::size(skip) == count * taps && std::size(bias) == units);
using Terms = std::array<float, count>;
inline Terms features(std::span<const float> p) {
  auto state = [&](int i) { return int(std::round(2 * p[i])); };
  // Continue beyond measured points with bounded slopes. Negative EQ
  // is an approximation, deliberately limited to avoid sign inversions.
  auto band = [&](int i) {
    float v = (p[i] - .5f) * 5;
    return v < 0 ? v / (1 - v) : v <= 1 ? v : 1 + (v - 1) * .4f;
  };
  float wet = p[12] >= .5f ? p[2] : 0;
  float drive = (p[0] - .5f) / .3f;
  if (drive < -1)
    drive = -1 + .25f * (drive + 1);
  // Character is virtual. Use the measured attack contrast as a tilt.
  float tilt = (p[1] - .4f) * .65f;
  Terms a{1,
          band(4),
          0,
          0,
          0,
          0,
          0,
          0,
          band(7),
          wet,
          wet * drive,
          4 * wet * (1 - p[2]),
          wet * ((state(10) == 0) - tilt),
          wet * ((state(10) == 2) + tilt),
          wet * (state(11) == 0),
          wet * (state(11) == 2)};
  constexpr int order[]{1, 0, 2};
  a[2 + order[state(8)]] = band(5);
  a[5 + order[state(9)]] = band(6);
  return a;
}
struct Kernel {
  std::array<float, 2 * taps> history{};
  std::array<float, units> zero{};
  std::array<moth::LinearRamp, taps + units> coefficients{};
  moth::LinearRamp gain{1};
  unsigned pos = 0;
  bool fresh = true;
  Terms previous{};
  Kernel() {
    for (int i = 0; i < units; i++)
      zero[i] = std::tanh(bias[i]);
    for (auto &c : coefficients)
      c.reset(48000, .01);
    gain.reset(48000, .01);
  }
  void reset() noexcept {
    pos = 0;
    history.fill(0);
    fresh = true;
    for (auto &c : coefficients)
      c.snap();
    gain.snap();
  }
  void setControls(std::span<const float> p) noexcept {
    auto a = features(p);
    if (a != previous) {
      previous = a;
      for (int k = 0; k < taps + units; k++) {
        float v = 0;
        for (int i = 0; i < count; i++)
          v += a[i] *
               (k < taps ? skip[i * taps + k] : output[i * units + k - taps]);
        coefficients[k].setTargetValue(v);
      }
    }
    gain.setTargetValue(std::pow(10.f, (p[3] - .5f) * 2.4f));
    if (fresh)
      reset();
  }
  float process(float sample) noexcept {
    fresh = false;
    // Smooth saturation beyond the physical probe range.
    float u = std::abs(sample);
    if (u > .015849f)
      sample = std::copysign(.015849f + .08f * std::tanh((u - .015849f) / .08f),
                             sample);
    pos = (pos + taps - 1) % taps;
    history[pos] = history[pos + taps] = sample * 320;
    auto x = history.data() + pos;
    float y = 0;
    for (int k = 0; k < taps; k++)
      y += coefficients[k].getNextValue() * x[k];
    for (int i = 0; i < units; i++) {
      float z = bias[i];
      for (int k = 0; k < memory; k++)
        z += hidden[i * memory + k] * x[k];
      y += coefficients[taps + i].getNextValue() * (std::tanh(z) - zero[i]);
    }
    return y * gain.getNextValue();
  }
};
} // namespace db
struct Voice : moth::Measured<db::Kernel> {
  bool load() { return true; }
};
