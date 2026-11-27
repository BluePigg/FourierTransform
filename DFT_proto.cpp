#include <cmath>
#include <complex>
#include <numbers>
#include <raylib.h>
#include <span>
#include <vector>

using Complex = std::complex<double>;
Complex I(0.0, 1.0);

std::vector<Complex> DFT(std::span<const double> sp, double T) {
  int N = sp.size();
  std::vector<Complex> result(N);

  for (int k = 0; k < N; k++) {
    Complex pre_op = -1.0 * I * 2.0 * std::numbers::pi * (double)k / T;
    for (int n = 0; n < N; n++) {
      result.at(k) += sp[n] * exp(pre_op * (double)n);
    }
  }
  return result;
}

template <typename Func>
std::vector<double> getFValue(Func function, double total_time, int n) {
  std::vector<double> result(n);
  for (int i = 0; i < n; i++) {
    double x = (double)((i + 1) * total_time) / (double)n;
    result.at(i) = function(x);
  }
  return result;
}

int main() {
  std::vector<double> v = getFValue(
      [](double x) {
        return 1.0 * std::sin(2.0 * std::numbers::pi * 3.0 * x) +
               0.5 * std::sin(2 * std::numbers::pi * 10 * x);
      },
      1, 64);
  std::vector<Complex> c = DFT(v, v.size());

  InitWindow(800, 800, "temp.");

  while (!WindowShouldClose()) {
    BeginDrawing();

    ClearBackground(WHITE);

    int N = c.size();
    double width = 10;
    double height_unit = 10;
    double interval = 1;
    for (int i = 0; i < N; i++) {
      double height = height_unit * std::abs(c.at(i));
      DrawRectangle(i * (width + interval), 800 - height, width, height, RED);
      DrawRectangle(i * (width + interval), 200, width,
                    v.at(i) * height_unit * 10, BLUE);
    }

    EndDrawing();
  }

  CloseWindow();

  return 0;
}
