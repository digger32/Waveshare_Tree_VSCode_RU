#pragma once
#include <cstdint>
namespace scene {
constexpr int size = 240;
void init();
void advance(int wind);
void tilt_indicator(bool sample_ok, bool ready, int offset_x, int offset_y);
void row(int y, uint8_t *rgb565_be); // 480 байт на строку
} // namespace scene
