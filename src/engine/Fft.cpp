#include "engine/Fft.h"

#include <numbers>
#include <utility>

namespace spliffly {

Fft::Fft(size_t size) : size_(size), twiddles_(size / 2), reversed_(size) {
  for (size_t i = 0; i < size / 2; ++i)
    twiddles_[i] = std::polar(1.0, -2.0 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(size));
  for (size_t i = 1, j = 0; i < size; ++i) {
    size_t bit = size >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    reversed_[i] = j;
  }
}

void Fft::forward(std::complex<double>* data) const { transform(data, false); }

void Fft::inverse(std::complex<double>* data) const {
  transform(data, true);
  const double scale = 1.0 / static_cast<double>(size_);
  for (size_t i = 0; i < size_; ++i) data[i] *= scale;
}

void Fft::transform(std::complex<double>* data, bool inverse) const {
  for (size_t i = 0; i < size_; ++i)
    if (i < reversed_[i]) std::swap(data[i], data[reversed_[i]]);
  for (size_t length = 2; length <= size_; length <<= 1) {
    const size_t half = length / 2;
    const size_t stride = size_ / length;
    for (size_t start = 0; start < size_; start += length)
      for (size_t k = 0; k < half; ++k) {
        const auto twiddle = twiddles_[k * stride];
        const double wr = twiddle.real();
        const double wi = inverse ? -twiddle.imag() : twiddle.imag();
        const auto even = data[start + k];
        const auto raw = data[start + k + half];
        const std::complex<double> odd{raw.real() * wr - raw.imag() * wi, raw.real() * wi + raw.imag() * wr};
        data[start + k] = even + odd;
        data[start + k + half] = even - odd;
      }
  }
}

}
