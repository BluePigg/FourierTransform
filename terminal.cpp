#include "FFT.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <map>
#include <mutex>
#include <numbers>
#include <pulse/def.h>
#include <pulse/error.h>
#include <pulse/pulseaudio.h>
#include <pulse/simple.h>
#include <queue>
#include <string>
#include <sys/ioctl.h>
#include <thread>
#include <unistd.h>
#include <vector>

typedef struct rgb {
  unsigned char r;
  unsigned char g;
  unsigned char b;
} rgb;

using Complex = std::complex<float>;

#define BUFFERSIZE 4096
#define pss_rate 44100

float pi = std::numbers::pi_v<float>;

float hz_unit = (float)pss_rate / (float)BUFFERSIZE;

struct winsize w{};
std::vector<std::string> UNIT_TXT = {"▁▁", "▂▂", "▃▃", "▄▄",
                                     "▅▅", "▆▆", "▇▇", "██"};
const std::map<float, rgb> const_stamp = {
    {1.0f / 6.0f, rgb{0xFF, 0xA5, 0xD6}}, {2.0f / 6.0f, rgb{0xFF, 0xD6, 0xEE}},
    {0.5, rgb{0xFF, 0xF0, 0xF1}},         {4.0f / 6.0f, rgb{0xEC, 0xD2, 0xE0}},
    {5.0f / 6.0f, rgb{0xCE, 0xD1, 0xF8}}, {1, rgb{0xA7, 0xAB, 0xDE}}};

int bar_count = 0;
int bar_beforesp = 0;
float bar_max = 0.0f;

float min_frq = 200;
float max_frq = 5000;

std::string final_buffer = "\033[H";

std::vector<float> flt_buffer(BUFFERSIZE);
std::vector<Complex> cmx_buffer(BUFFERSIZE);

std::vector<rgb> colors;

std::atomic<bool> running = true;
std::atomic<bool> resized = false;
std::mutex mtx;

std::string ansi_rgb(rgb color) {
  return std::format("\033[38;2;{};{};{}m", color.r, color.g, color.b);
}

rgb color_lerp_two(rgb start, rgb end, float percent) {
  rgb res_color{};

  res_color.r = std::lerp(start.r, end.r, percent);
  res_color.g = std::lerp(start.g, end.g, percent);
  res_color.b = std::lerp(start.b, end.b, percent);

  return res_color;
}

std::vector<rgb> color_lerp(int n, std::map<float, rgb> stamp) {
  std::vector<rgb> res_vec;
  std::queue<float> keys;
  for (auto pair : stamp) {
    if (pair.first > 1.0 || pair.first < 0.0)
      throw "stamp's percentage range is wrong (0<=x<=1)";
    keys.push(pair.first);
  }
  float prev_f = 0.0f;
  rgb prev_c = stamp.at(keys.front());
  for (int i = 0; i < n; i++) {
    float cur_p = (float)i / n;
    while (keys.size() > 1 && cur_p > keys.front()) {
      prev_f = keys.front();
      prev_c = stamp.at(prev_f);
      keys.pop();
    }
    res_vec.push_back(color_lerp_two(prev_c, stamp.at(keys.front()),
                                     (float)(cur_p - prev_f) /
                                         (float)(keys.front() - prev_f)));
  }
  return res_vec;
}

void process_sound() {
  std::vector<float> local_buffer(BUFFERSIZE);
  pa_sample_spec pss{
      .format = PA_SAMPLE_FLOAT32LE, .rate = pss_rate, .channels = 1};
  pa_buffer_attr pbuf{.maxlength = (uint32_t)-1,
                      .fragsize = (uint32_t)(BUFFERSIZE * (int)sizeof(float))};
  pa_simple *simple =
      pa_simple_new(nullptr, "audio", PA_STREAM_RECORD, "@DEFAULT_MONITOR@",
                    "visualizer", &pss, nullptr, &pbuf, nullptr);
  while (running) {
    {
      std::lock_guard<std::mutex> lock(mtx);
    }
    pa_simple_read(simple, local_buffer.data(), BUFFERSIZE * sizeof(float),
                   nullptr);
    {
      std::lock_guard<std::mutex> lock(mtx);
      flt_buffer = local_buffer;
    }
  }
}

void when_changed_window_size() {
  ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
  bar_count = (w.ws_col + 1) / 3;
  bar_beforesp = (w.ws_col + 1) % 3;
  if (bar_count % 2 != 0) {
    bar_count--;
  }
  SetFFTSettings(BUFFERSIZE);
  colors = color_lerp(w.ws_row, const_stamp);
  final_buffer.append("\033[2J");
}

void when_signal(int signum) {
  if (signum == SIGINT) {
    std::printf("\033[?1049l\033[?25h");
    running = false;
  } else if (signum == SIGWINCH) {
    resized = true;
  }
}

int main() {
  std::vector<float> prev_bar_buffer(BUFFERSIZE);
  std::vector<float> bar_buffer(BUFFERSIZE);
  std::vector<float> main_flt_buffer(BUFFERSIZE);

  std::printf("\033[?1049h\033[?25l");
  std::fflush(stdout);

  std::signal(SIGINT, when_signal);
  std::signal(SIGWINCH, when_signal);
  std::thread thr(process_sound);

  when_changed_window_size();

  while (running) {
    if (resized) {
      resized = false;
      when_changed_window_size();
    }
    if (bar_max > 0) {
      bar_max *= 0.995;
    }

    {
      std::lock_guard<std::mutex> lock(mtx);
      main_flt_buffer.resize(BUFFERSIZE);
      cmx_buffer.resize(BUFFERSIZE);
      main_flt_buffer = flt_buffer;
    }
    for (int i = 0; i < BUFFERSIZE; i++) {
      cmx_buffer.at(i) = main_flt_buffer.at(i) *
                         (0.5 * (1 - std::cos(2 * pi * i / BUFFERSIZE)));
    }

    FFT(BUFFERSIZE, cmx_buffer);
    for (int i = 0; i < BUFFERSIZE; i++) {
      main_flt_buffer.at(i) = std::abs(cmx_buffer.at(i));
    }

    bar_buffer.resize(bar_count);
    prev_bar_buffer.resize(bar_count);
    float prev_r = min_frq;
    float r = min_frq;
    float cmn_ratio = std::pow(max_frq / min_frq, 1.0f / (float)bar_count);
    for (int i = 0; i < bar_count; i++) {
      r *= cmn_ratio;

      float raw = 0;
      int pr_i = int(prev_r);
      int r_i = int(r);
      for (int j = pr_i; j < r_i; j++) {
        int idx = j / hz_unit;
        raw += main_flt_buffer.at(idx);
      }
      raw /= r - prev_r;
      prev_r = r;
      float d = std::log10(1.0f + raw);
      if (d > bar_max) {
        bar_max = d;
      }
      bar_buffer.at(i) = std::lerp(
          prev_bar_buffer.at(i), w.ws_row * (d / std::max(bar_max, 1.0f)), 0.1);
    }

    std::string space(bar_beforesp, ' ');
    for (int y = 0; y < w.ws_row; y++) {
      rgb cur_color = colors.at(y);
      final_buffer.append(ansi_rgb(cur_color) + space);
      for (int i = 0; i < bar_count; i++) {
        float delta = std::max(
            std::min(bar_buffer.at(i) - (w.ws_row - y), 7.0f / 8.0f), 0.0f);
        std::string bar_unit = UNIT_TXT.at((int)(delta * 8));
        if (y != w.ws_row - 1 && bar_unit == UNIT_TXT.at(0))
          bar_unit = "  ";
        bar_unit.append((i >= bar_count - 1) ? "" : " ");
        final_buffer.append(bar_unit);
      }
      final_buffer.append("\n");
    }
    final_buffer.erase(final_buffer.size() - 1);

    prev_bar_buffer = bar_buffer;

    std::printf("%s", final_buffer.c_str());
    std::fflush(stdout);

    final_buffer.clear();
    final_buffer = "\033[H";

    std::this_thread::sleep_for(std::chrono::milliseconds(8));
  }

  thr.join();

  return 0;
}
