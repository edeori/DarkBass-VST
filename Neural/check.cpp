#include "DarkBassNeural/Product.hpp"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>

using Params = std::array<float, std::size(controls)>;
int main() {
  Params p{};
  for (int j = 0; j < 13; j++)
    p[j] = controls[j].initial;
  p[12] = 0;
  auto clean = db::features(p);
  for (int i : {0, 1, 2, 10, 11}) {
    auto q = p;
    q[i] = 0;
    assert(db::features(q) == clean);
  }
  p[12] = 1;
  for (int j = 0; j < 8; j++) {
    auto q = p;
    for (int k = 0; k < 1000; k++) {
      q[j] = k * .001f;
      auto left = db::features(q);
      q[j] = (k + 1) * .001f;
      auto right = db::features(q);
      for (int l = 0; l < 16; l++)
        assert(std::abs(left[l] - right[l]) < .006f);
    }
  }
  for (double rate : {44100., 48000., 88200., 96000., 192000.}) {
    Voice voice;
    voice.prepare(rate);
    float energy = 0;
    for (int n = 0; n < 20000; n++) {
      if (n % 43 == 0) {
        for (int i = 0; i < 13; i++)
          p[i] = float((n * (i + 7)) % 101) / 100;
        voice.setControls(p);
      }
      float out = voice.process(std::sin(n * .017f));
      assert(std::isfinite(out));
      energy += out * out;
    }
    assert(energy > 0);
    voice.reset();
    assert(voice.process(0) == 0);
  }
  if (auto file = std::getenv("DARKBASS_PARITY")) {
    std::ifstream in(file, std::ios::binary);
    std::array<db::Kernel, 16> net;
    for (auto &k : net) {
      in.read(reinterpret_cast<char *>(p.data()), sizeof(p));
      k.setControls(p);
    }
    float row[17], error = 0;
    int frames = 0;
    while (in.read(reinterpret_cast<char *>(row), sizeof(row))) {
      for (int i = 0; i < 16; i++)
        error = std::max(error, std::abs(net[i].process(row[0]) - row[i + 1]));
      frames++;
    }
    std::cout << frames << " frames, max error " << error << std::endl;
    assert(frames == 124060 && error < 1e-6f);
  }
}
