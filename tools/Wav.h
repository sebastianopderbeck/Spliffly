#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

struct Audio {
  double rate = 44100;
  std::vector<std::vector<float>> channels;
};

inline Audio readWav(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  std::vector<char> bytes((std::istreambuf_iterator<char>(file)), {});
  if (bytes.size() < 44 || std::memcmp(bytes.data(), "RIFF", 4) != 0) throw std::runtime_error("WAV invalido: " + path);
  Audio audio;
  uint16_t channels = 0;
  for (size_t at = 12; at + 8 <= bytes.size();) {
    uint32_t size;
    std::memcpy(&size, &bytes[at + 4], 4);
    if (!std::memcmp(&bytes[at], "fmt ", 4)) {
      uint32_t rate;
      uint16_t bits;
      std::memcpy(&channels, &bytes[at + 10], 2);
      std::memcpy(&rate, &bytes[at + 12], 4);
      std::memcpy(&bits, &bytes[at + 22], 2);
      if (bits != 32) throw std::runtime_error("Se espera WAV float de 32 bits");
      audio.rate = rate;
      audio.channels.resize(channels);
    } else if (!std::memcmp(&bytes[at], "data", 4)) {
      if (!channels) throw std::runtime_error("WAV sin formato");
      const size_t usable = std::min<size_t>(size, bytes.size() - at - 8) / 4 / channels * channels;
      for (size_t i = 0; i < usable; ++i) {
        float value;
        std::memcpy(&value, &bytes[at + 8 + i * 4], 4);
        audio.channels[i % channels].push_back(value);
      }
    }
    at += 8 + static_cast<size_t>(size) + (size & 1);
  }
  if (audio.channels.empty() || audio.channels[0].empty()) throw std::runtime_error("WAV sin audio");
  return audio;
}

inline void writeWav(const std::string& path, const Audio& audio) {
  std::ofstream file(path, std::ios::binary);
  const auto put = [&](auto value) { file.write(reinterpret_cast<const char*>(&value), sizeof(value)); };
  const uint16_t channels = audio.channels.size();
  const uint32_t rate = audio.rate, size = audio.channels[0].size() * channels * 2;
  file.write("RIFF", 4); put(uint32_t(36 + size)); file.write("WAVEfmt ", 8); put(uint32_t(16));
  put(uint16_t(1)); put(channels); put(rate); put(uint32_t(rate * channels * 2)); put(uint16_t(channels * 2)); put(uint16_t(16));
  file.write("data", 4); put(size);
  for (size_t i = 0; i < audio.channels[0].size(); ++i)
    for (const auto& channel : audio.channels) put(static_cast<int16_t>(std::lround(std::clamp(channel[i], -1.0f, 1.0f) * 32767)));
}
