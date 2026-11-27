#include "FFT.hpp"
#include <atomic>
#include <complex>
#include <cstdlib>
#include <mutex>
#include <pulse/error.h>
#include <pulse/pulseaudio.h>
#include <pulse/simple.h>
#include <raylib.h>
#include <thread>
#include <vector>

#define BUFFER_SIZE 2048
#define WinSiz 800
#define SCALAR 200
#define NOW_RSIZE_RATIO 0.8

std::vector<float> buffer(BUFFER_SIZE);
std::vector<float> pre_rect_size(BUFFER_SIZE);
std::vector<std::complex<float>> comp_buffer(BUFFER_SIZE);

std::mutex mtx;
std::atomic<bool> running = true;

void audio_work() {
  std::vector<float> local_buffer(BUFFER_SIZE);
  pa_sample_spec pss{PA_SAMPLE_FLOAT32LE, 44100, 1};
  pa_buffer_attr att{.maxlength = (uint32_t)-1,
                     .fragsize = BUFFER_SIZE * sizeof(float)};
  pa_simple *simp = pa_simple_new(nullptr, "visualizer", PA_STREAM_RECORD,
                                  "@DEFAULT_MONITOR@", "visualizer_audio", &pss,
                                  nullptr, &att, nullptr);
  while (running) {
    pa_simple_read(simp, local_buffer.data(), BUFFER_SIZE * sizeof(float),
                   nullptr);
    {
      std::lock_guard<std::mutex> lock(mtx);
      buffer = local_buffer;
    }
  }

  pa_simple_free(simp);
}

int main() {
  SetFFTSettings(BUFFER_SIZE);
  SetTargetFPS(60);
  InitWindow(WinSiz, WinSiz, "Visualizer.");

  std::thread t(audio_work);
  while (!WindowShouldClose()) {
    std::vector<float> local_buffer;
    {
      std::lock_guard<std::mutex> lock(mtx);
      local_buffer = buffer;
    }
    for (int i = 0; i < BUFFER_SIZE; i++) {
      comp_buffer.at(i) = local_buffer.at(i);
    }

    FFT(BUFFER_SIZE, comp_buffer);

    BeginDrawing();

    ClearBackground(BLACK);

    int loop_count = 256;
    for (int i = 0; i < loop_count; i++) {
      float rect_size_proto =
          std::log10(1.0f + std::abs(comp_buffer.at(i))) * SCALAR;
      float rect_size = rect_size_proto * NOW_RSIZE_RATIO +
                        rect_size_proto * (1.0 - NOW_RSIZE_RATIO);
      pre_rect_size.at(i) = rect_size;
      DrawRectangle(WinSiz * float((float)i / (float)loop_count),
                    (WinSiz - rect_size) / 2, (float)WinSiz / loop_count,
                    rect_size, WHITE);
    }

    EndDrawing();
  }

  CloseWindow();

  running = false;
  t.join();

  return 0;
}
