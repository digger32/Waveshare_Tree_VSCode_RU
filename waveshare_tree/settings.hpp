#pragma once
namespace settings {
constexpr int brightness = 55; // 1..100 %
constexpr int snowflakes = 38; // 0..80
constexpr bool tilt = true;
constexpr bool tilt_diagnostics = false; // Показывать отклик осей X и Y
constexpr bool use_y_axis = false;
constexpr int wind_sign = 1; // 1 или -1
constexpr int rotation = 0;  // 0, 90, 180, 270
static_assert(brightness >= 1 && brightness <= 100);
static_assert(snowflakes >= 0 && snowflakes <= 80);
static_assert(wind_sign == 1 || wind_sign == -1);
static_assert(rotation == 0 || rotation == 90 || rotation == 180 || rotation == 270);
} // namespace settings
