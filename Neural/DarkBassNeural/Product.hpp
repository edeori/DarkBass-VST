#pragma once
#include "Weights.hpp"
#include <moth/Smoothing.hpp>
#include <moth/Voice.hpp>

namespace db {
inline constexpr const char *profiles[] = {
    "01 Clean",       "02 Bass +",    "04 Lo 500 +",   "05 Lo 250 +",
    "06 Lo 1k +",     "08 Hi 1.5k +", "09 Hi 750 +",   "10 Hi 3k +",
    "12 Treble +",    "14 Drive 9",   "15 Drive 12",   "16 Blend 50",
    "18 Attack Down", "19 Attack Up", "20 Grunt Down", "21 Grunt Up"};
constexpr int count = std::size(profiles), taps = 256, units = 24, memory = 48;
static_assert(std::size(hidden) == units * memory &&
              std::size(output) == units * count &&
              std::size(skip) == count * taps &&
              std::size(linear) == count * taps && std::size(bias) == units);

struct Kernel {
  std::array<float, 2 * taps> history{};
  std::array<float, units> zero{};
  std::array<moth::LinearRamp, count> weights{};
  moth::LinearRamp pad{.063095734f}, gain{1}, wet{1}, neural{1};
  unsigned pos = 0;
  bool fresh = true;
  Kernel() {
    for (int i = 0; i < units; i++)
      zero[i] = std::tanh(bias[i]);
    weights[0].setTargetValue(1);
    for (auto &w : weights)
      w.reset(48000, .01);
    for (auto *r : {&pad, &gain, &wet, &neural})
      r->reset(48000, .01);
  }
  void reset() noexcept {
    history.fill(0);
    pos = 0;
    fresh = true;
    for (auto &w : weights)
      w.snap();
    for (auto *r : {&pad, &gain, &wet, &neural})
      r->snap();
  }
  void setControls(std::span<const float> p) noexcept {
    int selected =
        std::clamp(int(std::round(p[1] * (count - 1))), 0, count - 1);
    for (int i = 0; i < count; i++)
      weights[i].setTargetValue(i == selected ? 1 : 0);
    pad.setTargetValue(std::pow(10.f, (48 * p[0] - 48) / 20.f));
    gain.setTargetValue(std::pow(10.f, (48 * p[4] - 24) / 20.f));
    neural.setTargetValue(p[2] >= .5f ? 1 : 0);
    wet.setTargetValue(p[3]);
    if (fresh)
      reset();
  }
  static float dot(const float *x, const float *w, int n) noexcept {
    float a = 0, b = 0, c = 0, d = 0;
    for (int i = 0; i < n; i += 4) {
      a += x[i] * w[i];
      b += x[i + 1] * w[i + 1];
      c += x[i + 2] * w[i + 2];
      d += x[i + 3] * w[i + 3];
    }
    return (a + b) + (c + d);
  }
  float process(float sample) noexcept {
    fresh = false;
    float atten = pad.getNextValue(), mix = wet.getNextValue(),
          amount = neural.getNextValue();
    // Constrain the model input to the measured peak. Pad is compensated.
    float u = 320.f * std::clamp(sample * atten, -.015849f, .015849f);
    pos = (pos + taps - 1) % taps;
    history[pos] = history[pos + taps] = u;
    const float *x = history.data() + pos;
    float z[units]{};
    if (amount > 0)
      for (int i = 0; i < units; i++)
        z[i] =
            std::tanh(dot(x, hidden + memory * i, memory) + bias[i]) - zero[i];
    float y = 0;
    for (int i = 0; i < count; i++) {
      float w = weights[i].getNextValue();
      if (!w)
        continue;
      if (amount > 0)
        y +=
            w * amount *
            (dot(x, skip + i * taps, taps) + dot(z, output + i * units, units));
      if (amount < 1)
        y += w * (1 - amount) * dot(x, linear + i * taps, taps);
    }
    return gain.getNextValue() * std::lerp(sample, y / atten, mix);
  }
};
} // namespace db
inline constexpr moth::Control controls[] = {
    {"Input Pad", .5f, 0, {}, "dB", -48, 0},
    {"Capture", 0, 15, db::profiles},
    {"Neural", 1, 1},
    {"Mix", 1, 0, {}, "%", 0, 100},
    {"Output", .5f, 0, {}, "dB", -24, 24}};
struct Voice : moth::Measured<db::Kernel> {
  bool load() { return true; }
};
