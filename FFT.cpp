#include "FFT.h"
#include <cmath>
#include <complex>
#include <numbers>
#include <utility>
#include <vector>

using Complex = std::complex<float>;
Complex I(0.0, 1.0);

std::vector<Complex> w_array;
std::vector<int> x_index;
Complex for_w = -I * 2.0f * std::numbers::pi_v<float>;

bool isPowerOf2(unsigned int N) { return N != 0 && ((N & (N - 1)) == 0); }

// Call it before call FFT function
void SetFFTSettings(unsigned int N) {
  if (!isPowerOf2(N)) {
    return;
  }
  w_array.clear();
  x_index.clear();

  w_array.reserve(N);
  x_index.reserve(N);
  // Creates pre-operated W table
  for (int k = 0; k < N / 2; k++) {
    w_array.push_back(exp(for_w * (float)k / (float)N));
  }
  for (int k = 0; k < N / 2; k++) {
    w_array.push_back(-w_array.at(k));
  }

  // Creates bit reversal table
  int logN = (int)std::log2((float)N);
  for (int i = 0; i < N; i++) {
    int temp = i;
    int rev = 0;
    for (int j = 0; j < logN; j++) {
      rev = (rev << 1) | (temp & 1);
      temp >>= 1;
    }
    x_index.push_back(rev);
  }
}

void FFT(unsigned int N, std::vector<Complex> &X) {
  int logN = std::log2(N);
  // Bit reverse sort
  for (int i = 0; i < N; i++) {
    int rev = x_index.at(i);
    if (i < rev) {
      std::swap(X.at(i), X.at(rev));
    }
  }

  int length = 2;
  for (int _ = 0; _ < logN; _++) {
    for (int i = 0; i < N / 2; i++) {
      int unit = length / 2;
      int index = i + unit * (i / unit);
      Complex a = X.at(index);
      Complex b = X.at(index + (length / 2));
      Complex wb = w_array.at((i % unit) * N / length) * b;
      X.at(index) = a + wb;
      X.at(index + unit) = a - wb;
    }

    length *= 2;
  }
}

int main() { return 0; }
