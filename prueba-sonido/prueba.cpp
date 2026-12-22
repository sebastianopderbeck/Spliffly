#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using Complex = std::complex<double>;
using Channel = std::vector<double>;
constexpr double kPi = 3.14159265358979323846;

struct Audio { double rate = 44100; std::vector<Channel> channels; };
struct Settings { std::set<int> notes; double color = 100; double low = 100; double high = 6000; };

double midiToHz(double midi) { return 440.0 * std::pow(2.0, (midi - 69.0) / 12.0); }
double hzToMidi(double hz) { return 69.0 + 12.0 * std::log2(hz / 440.0); }

int nearestNote(double midi, const std::set<int>& notes) {
  const int center = static_cast<int>(std::lround(midi));
  int best = center;
  double bestDistance = 1e9;
  for (int note = center - 12; note <= center + 12; ++note) {
    const double distance = std::abs(note - midi);
    if (notes.count(((note % 12) + 12) % 12) && distance < bestDistance) { best = note; bestDistance = distance; }
  }
  return best;
}

Audio readWav(const std::string& path) {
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

void writeWav(const std::string& path, const Audio& audio) {
  std::ofstream file(path, std::ios::binary);
  const auto put = [&](auto value) { file.write(reinterpret_cast<const char*>(&value), sizeof(value)); };
  const uint16_t channels = audio.channels.size();
  const uint32_t rate = audio.rate, size = audio.channels[0].size() * channels * 2;
  file.write("RIFF", 4); put(uint32_t(36 + size)); file.write("WAVEfmt ", 8); put(uint32_t(16));
  put(uint16_t(1)); put(channels); put(rate); put(uint32_t(rate * channels * 2)); put(uint16_t(channels * 2)); put(uint16_t(16));
  file.write("data", 4); put(size);
  for (size_t i = 0; i < audio.channels[0].size(); ++i)
    for (const auto& channel : audio.channels) put(int16_t(std::lround(std::clamp(channel[i], -1.0, 1.0) * 32767)));
}

void fft(std::vector<Complex>& data, bool inverse) {
  const size_t size = data.size();
  for (size_t i = 1, j = 0; i < size; ++i) {
    size_t bit = size >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(data[i], data[j]);
  }
  for (size_t length = 2; length <= size; length <<= 1) {
    const Complex step = std::polar(1.0, (inverse ? 2 : -2) * kPi / length);
    for (size_t i = 0; i < size; i += length) {
      Complex twiddle = 1;
      for (size_t k = 0; k < length / 2; ++k, twiddle *= step) {
        const Complex even = data[i + k], odd = data[i + k + length / 2] * twiddle;
        data[i + k] = even + odd;
        data[i + k + length / 2] = even - odd;
      }
    }
  }
  if (inverse) for (auto& value : data) value /= double(size);
}

Channel filterBank(const Channel& input, double rate, const Settings& settings) {
  constexpr int kPerSemitone = 2, kControl = 16;
  constexpr double kHalfWidth = 0.25;
  struct Band { Complex pole, state, previous, correlation, rotation = 1; double gain, energy = 0; int target; };
  struct Target { double phase = 0, advance = 0; };
  std::vector<Band> bands;
  std::map<int, Target> targets;
  for (double midi = hzToMidi(settings.low); midi <= hzToMidi(settings.high); midi += 1.0 / kPerSemitone) {
    const double hz = midiToHz(midi), radius = std::exp(-2 * kPi * hz * kHalfWidth * std::log(2.0) / 12 / rate);
    bands.push_back({std::polar(radius, 2 * kPi * hz / rate), 0, 0, 0, 1, 1 - radius, 0, nearestNote(midi, settings.notes)});
  }
  const double scale = 1.0 / (kPi * kHalfWidth * kPerSemitone);
  const double keep = std::exp(-1.0 / (0.008 * rate)), glide = 1 - std::exp(-1.0 / (0.004 * rate));
  Channel output(input.size());
  for (size_t i = 0; i < input.size(); ++i) {
    for (auto& band : bands) {
      band.previous = band.state;
      band.state = band.pole * band.state + band.gain * input[i];
      band.correlation = keep * band.correlation + (1 - keep) * band.state * std::conj(band.previous);
    }
    if (i % kControl == 0) {
      std::map<int, std::pair<double, double>> sums;
      for (auto& band : bands) {
        const double advance = std::arg(band.correlation), energy = std::abs(band.correlation);
        if (energy > 1e-12 && advance > 0) {
          const double midi = hzToMidi(advance * rate / 2 / kPi);
          const int candidate = nearestNote(midi, settings.notes);
          if (std::abs(candidate - midi) + 0.1 < std::abs(band.target - midi)) band.target = candidate;
        }
        auto& sum = sums[band.target];
        sum.first += energy * advance;
        sum.second += energy;
      }
      for (const auto& [note, sum] : sums) {
        const double wanted = 2 * kPi * midiToHz(note) / rate;
        targets[note].advance = sum.second > 1e-12 ? wanted - sum.first / sum.second : 0;
      }
    }
    for (auto& [note, target] : targets) target.phase = std::remainder(target.phase + target.advance, 2 * kPi);
    std::map<int, Complex> rotations;
    for (const auto& [note, target] : targets) rotations[note] = std::polar(1.0, target.phase);
    double change = 0;
    for (auto& band : bands) {
      band.rotation += glide * (rotations[band.target] - band.rotation);
      change += std::real(band.state * (band.rotation - 1.0));
    }
    output[i] = input[i] + 2 * scale * change;
  }
  return output;
}

Channel spectral(const Channel& input, double rate, const Settings& settings) {
  constexpr int kSize = 4096, kHop = kSize / 8;
  std::vector<double> window(kSize);
  for (int i = 0; i < kSize; ++i) window[i] = 0.5 - 0.5 * std::cos(2 * kPi * i / kSize);
  Channel padded(input.size() + 2 * kSize), output(padded.size());
  std::copy(input.begin(), input.end(), padded.begin() + kSize);
  std::vector<double> phases(kSize / 2 + 1), oldMagnitudes(kSize / 2 + 1);
  std::vector<Complex> oldFrame(kSize / 2 + 1);
  double averageFlux = 0;
  for (size_t start = 0; start + kSize <= padded.size(); start += kHop) {
    std::vector<Complex> frame(kSize), shifted(kSize);
    for (int i = 0; i < kSize; ++i) frame[i] = padded[start + i] * window[i];
    fft(frame, false);
    std::vector<double> magnitudes(kSize / 2 + 1), nextPhases(kSize / 2 + 1);
    double flux = 0, total = 1e-9;
    for (int k = 0; k <= kSize / 2; ++k) {
      magnitudes[k] = std::abs(frame[k]);
      flux += std::max(0.0, magnitudes[k] - oldMagnitudes[k]);
      total += magnitudes[k];
    }
    const bool attack = flux / total > 0.35 && flux > 1.5 * averageFlux;
    averageFlux = 0.8 * averageFlux + 0.2 * flux;
    std::vector<int> peaks;
    for (int k = 2; k < kSize / 2 - 2; ++k)
      if (magnitudes[k] > magnitudes[k - 1] && magnitudes[k] >= magnitudes[k + 1] && magnitudes[k] > magnitudes[k - 2] && magnitudes[k] > magnitudes[k + 2]) peaks.push_back(k);
    int from = 0;
    for (size_t p = 0; p <= peaks.size(); ++p) {
      if (p == peaks.size()) { for (int k = from; k <= kSize / 2; ++k) shifted[k] += frame[k]; break; }
      const int peak = peaks[p];
      int until = kSize / 2;
      if (p + 1 < peaks.size()) until = std::min_element(magnitudes.begin() + peak, magnitudes.begin() + peaks[p + 1]) - magnitudes.begin();
      const double expected = 2 * kPi * peak * kHop / kSize;
      const double deviation = std::remainder(std::arg(frame[peak] * std::conj(oldFrame[peak])) - expected, 2 * kPi);
      const double hz = (peak + deviation * kSize / (2 * kPi * kHop)) * rate / kSize;
      double delta = 0, phase = 0;
      if (hz >= settings.low && hz <= settings.high) {
        delta = midiToHz(nearestNote(hzToMidi(hz), settings.notes)) - hz;
        phase = attack ? 0 : std::remainder(phases[peak] + 2 * kPi * delta * kHop / rate, 2 * kPi);
      }
      const int offset = std::lround(delta * kSize / rate);
      const Complex rotation = std::polar(1.0, phase);
      for (int k = from; k <= until; ++k) {
        const int to = k + offset;
        if (to >= 0 && to <= kSize / 2) shifted[to] += frame[k] * rotation;
        nextPhases[k] = phase;
      }
      from = until + 1;
    }
    for (int k = 1; k < kSize / 2; ++k) shifted[kSize - k] = std::conj(shifted[k]);
    fft(shifted, true);
    for (int i = 0; i < kSize; ++i) output[start + i] += shifted[i].real() * window[i] / 3.0;
    phases = nextPhases;
    oldMagnitudes = magnitudes;
    std::copy(frame.begin(), frame.begin() + kSize / 2 + 1, oldFrame.begin());
  }
  return Channel(output.begin() + kSize, output.begin() + kSize + input.size());
}

Channel resonate(const Channel& input, double rate, const Settings& settings, double amount) {
  struct Resonator { Complex pole, state; double gain; };
  std::vector<Resonator> bank;
  for (int note = std::ceil(hzToMidi(settings.low)); note <= hzToMidi(settings.high); ++note)
    if (settings.notes.count(note % 12)) {
      const double radius = std::exp(-6.9 / (0.9 * rate));
      bank.push_back({std::polar(radius, 2 * kPi * midiToHz(note) / rate), 0, 1 - radius});
    }
  Channel output = input;
  for (size_t i = 0; i < input.size(); ++i) {
    double sum = 0;
    for (auto& resonator : bank) {
      resonator.state = resonator.pole * resonator.state + resonator.gain * input[i];
      sum += resonator.state.real();
    }
    output[i] += 2 * 1.4 * amount * sum;
  }
  return output;
}

Audio process(const Audio& audio, const std::string& engine, const Settings& settings) {
  Audio result{audio.rate, {}};
  for (const auto& channel : audio.channels) {
    const Channel tuned = engine == "banco" ? filterBank(channel, audio.rate, settings) : spectral(channel, audio.rate, settings);
    const double mix = std::min(settings.color, 100.0) / 100, extra = std::max(0.0, settings.color - 100) / 100;
    Channel wet = extra > 0 ? resonate(tuned, audio.rate, settings, extra) : tuned;
    for (size_t i = 0; i < wet.size(); ++i) wet[i] = wet[i] * mix + channel[i] * (1 - mix);
    result.channels.push_back(wet);
  }
  return result;
}

double rms(const Audio& audio) {
  double sum = 0, count = 0;
  for (const auto& channel : audio.channels) for (double value : channel) { sum += value * value; ++count; }
  return std::sqrt(sum / count);
}

void matchLevel(Audio& audio, double level) {
  double gain = level / std::max(1e-9, rms(audio)), peak = 0;
  for (const auto& channel : audio.channels) for (double value : channel) peak = std::max(peak, std::abs(value));
  gain = std::min(gain, 0.98 / std::max(1e-9, peak));
  for (auto& channel : audio.channels) for (double& value : channel) value *= gain;
}

double inKeyShare(const Channel& input, double rate, const Settings& settings) {
  constexpr int kSize = 16384;
  double inside = 0, total = 0;
  for (size_t start = 0; start + kSize <= input.size(); start += kSize / 4) {
    std::vector<Complex> frame(kSize);
    for (int i = 0; i < kSize; ++i) frame[i] = input[start + i] * (0.5 - 0.5 * std::cos(2 * kPi * i / kSize));
    fft(frame, false);
    for (int k = settings.low * kSize / rate + 1; k < settings.high * kSize / rate; ++k) {
      const double left = std::abs(frame[k - 1]), here = std::abs(frame[k]), right = std::abs(frame[k + 1]);
      if (here <= left || here < right || here < 1e-6) continue;
      const double bend = 0.5 * std::log((left + 1e-12) / (right + 1e-12)) / std::log((left + 1e-12) * (right + 1e-12) / (here * here));
      const double midi = hzToMidi((k + bend) * rate / kSize);
      total += here * here;
      if (std::abs(nearestNote(midi, settings.notes) - midi) < 0.25) inside += here * here;
    }
  }
  return total > 0 ? 100 * inside / total : 0;
}

double attackSharpness(const Channel& input, double rate) {
  const size_t block = rate * 0.005;
  std::vector<double> energies;
  for (size_t start = 0; start + block <= input.size(); start += block) {
    double sum = 0;
    for (size_t i = start + 1; i < start + block; ++i) sum += std::pow(input[i] - input[i - 1], 2);
    energies.push_back(std::sqrt(sum));
  }
  double rise = 0, total = 1e-12;
  for (size_t i = 1; i < energies.size(); ++i) { rise += std::pow(std::max(0.0, energies[i] - energies[i - 1]), 2); total += energies[i] * energies[i]; }
  return rise / total;
}

Audio demo(const std::string& kind) {
  Audio audio{44100, {Channel(44100 * 8)}};
  auto& out = audio.channels[0];
  std::mt19937 random(7);
  std::uniform_real_distribution<double> noise(-1, 1);
  const auto note = [&](double start, double midi, double length, double level) {
    const double hz = midiToHz(midi);
    for (size_t i = 0; i < length * 44100 && start * 44100 + i < out.size(); ++i) {
      const double t = i / 44100.0;
      double value = 0;
      for (int h = 1; h <= 9 && h * hz < 15000; ++h) value += std::sin(2 * kPi * hz * h * t) * std::pow(h, -1.3) * std::exp(-t * (0.9 + h * 0.7));
      out[size_t(start * 44100) + i] += level * value * std::min(1.0, t / 0.003) * std::min(1.0, (length - t) / 0.02);
    }
  };
  if (kind != "melodia") {
    const std::vector<std::vector<int>> chords{{53, 60, 64, 69}, {50, 57, 60, 65}, {48, 55, 59, 64}, {52, 56, 59, 62}};
    for (int bar = 0; bar < 4; ++bar) for (int midi : chords[bar]) note(bar * 2.0, midi, 1.95, 0.11);
  } else {
    const std::vector<int> line{64, 65, 67, 68, 71, 70, 69, 66, 64, 61, 62, 63, 64, 72, 73, 76};
    for (size_t i = 0; i < line.size(); ++i) note(i * 0.5, line[i], 0.48, 0.3);
  }
  if (kind == "mezcla")
    for (int beat = 0; beat < 32; ++beat) {
      const size_t start = beat * 0.25 * 44100;
      for (size_t i = 0; i < 9000 && start + i < out.size(); ++i) {
        const double t = i / 44100.0;
        if (beat % 4 == 0) out[start + i] += 0.5 * std::sin(2 * kPi * (50 * t + 5 * (1 - std::exp(-t * 35)))) * std::exp(-t * 14);
        if (beat % 8 == 4) out[start + i] += 0.25 * noise(random) * std::exp(-t * 28);
        out[start + i] += 0.07 * noise(random) * std::exp(-t * 90);
      }
    }
  return audio;
}

std::set<int> scaleNotes(int root, const std::string& name) {
  const std::map<std::string, std::vector<int>> scales{{"mayor", {0, 2, 4, 5, 7, 9, 11}}, {"menor", {0, 2, 3, 5, 7, 8, 10}}, {"penta-mayor", {0, 2, 4, 7, 9}}, {"penta-menor", {0, 3, 5, 7, 10}}, {"frigia", {0, 1, 4, 5, 7, 8, 10}}};
  if (!scales.count(name)) throw std::runtime_error("Escala desconocida: " + name);
  std::set<int> notes;
  for (int interval : scales.at(name)) notes.insert((root + interval) % 12);
  return notes;
}

int main(int count, char** values) {
  try {
    const std::vector<std::string> args(values + 1, values + count);
    if (args.size() == 3 && args[0] == "demo") { writeWav(args[2], demo(args[1])); return 0; }
    if (args.size() != 5 || args[0] != "procesar") throw std::runtime_error("Uso: prueba procesar entrada.wav carpeta tonica escala | prueba demo tipo salida.wav");
    const std::vector<std::string> names{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const auto root = std::find(names.begin(), names.end(), args[3]);
    if (root == names.end()) throw std::runtime_error("Tonica desconocida: " + args[3]);
    Settings settings;
    settings.notes = scaleNotes(root - names.begin(), args[4]);
    Audio original = readWav(args[1]);
    matchLevel(original, 0.12);
    const double level = rms(original), seconds = original.channels[0].size() / original.rate;
    writeWav(args[2] + "/original.wav", original);
    std::printf("%-14s en escala %5.1f%%  ataque %.3f\n", "original", inKeyShare(original.channels[0], original.rate, settings), attackSharpness(original.channels[0], original.rate));
    for (const std::string engine : {"banco", "espectral"})
      for (int color : {50, 100, 200}) {
        settings.color = color;
        const auto begin = std::chrono::steady_clock::now();
        Audio result = process(original, engine, settings);
        const double spent = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
        const double added = 20 * std::log10(rms(result) / level);
        matchLevel(result, level);
        const std::string name = engine + "-" + std::to_string(color);
        writeWav(args[2] + "/" + name + ".wav", result);
        std::printf("%-14s en escala %5.1f%%  ataque %.3f  CPU %4.1f%% del tiempo real  volumen %+.1f dB\n", name.c_str(), inKeyShare(result.channels[0], result.rate, settings), attackSharpness(result.channels[0], result.rate), 100 * spent / seconds, added);
      }
    return 0;
  } catch (const std::exception& error) {
    std::fprintf(stderr, "Error: %s\n", error.what());
    return 1;
  }
}
