#pragma once

#include <complex>
#include <cstddef>
#include <vector>

namespace spliffly {

class Fft {
public:
  explicit Fft(size_t size);
  void forward(std::complex<double>* data) const;
  void inverse(std::complex<double>* data) const;

private:
  void transform(std::complex<double>* data, bool inverse) const;

  size_t size_;
  std::vector<std::complex<double>> twiddles_;
  std::vector<size_t> reversed_;
};

}
