#pragma once

#include <complex>
#include <vector>

using Complex = std::complex<float>;

bool isPowerOf2(unsigned int N);
void SetFFTSettings(unsigned int N);
void FFT(unsigned int N, std::vector<Complex> &X);
