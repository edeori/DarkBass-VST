#include "DarkBassNeural/Product.hpp"
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>

int main() {
  for (float neural : {0.f, 1.f})
    for (int i = 0; i < 16; ++i) {
      Voice voice;
      voice.prepare(48000);
      std::array<float, 5> p{1, i / 15.f, neural, 1, .5f};
      voice.setControls(p);
      assert(voice.process(0) == 0);
      float energy = 0;
      for (int n = 0; n < 512; n++) {
        float s = voice.process(n == 0 ? .01f : 0);
        assert(std::isfinite(s));
        energy += s * s;
        if (n >= 256)
          assert(s == 0);
      }
      assert(energy > 1e-10);
      voice.reset();
      assert(voice.process(0) == 0);
    }
  for (double rate : {44100., 48000., 88200., 96000., 192000.}) {
    Voice voice;
    voice.prepare(rate);
    for (int n = 0; n < 5000; n++) {
      if (n % 43 == 0)
        voice.setControls(
            std::array<float, 5>{.5f, (n % 16) / 15.f, float(n % 2), 1, .5f});
      assert(std::isfinite(voice.process(std::sin(n * .017f))));
    }
  }
  if (auto file = std::getenv("DARKBASS_PARITY")) {
    std::ifstream in(file, std::ios::binary);
    std::array<db::Kernel, 16> net;
    for (int i = 0; i < 16; i++)
      net[i].setControls(std::array<float, 5>{1, i / 15.f, 1, 1, .5f});
    float row[17], error = 0;
    int frames = 0;
    while (in.read(reinterpret_cast<char *>(row), sizeof(row))) {
      for (int i = 0; i < 16; i++)
        error = std::max(error, std::abs(net[i].process(row[0]) - row[i + 1]));
      ++frames;
    }
    std::cout << "Frames " << frames << " max absolute error " << error
              << std::endl;
    assert(frames == 124060 && error < 1.e-6f);
  }
}
