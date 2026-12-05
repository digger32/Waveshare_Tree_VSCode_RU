#pragma once
#include <algorithm>
#include <cmath>

struct Acceleration {
    int x, y, z;
};

// QMI8658 at +/-8 g: one g is 4096 counts.
class TiltReference {
    static constexpr int samples = 16;
    static constexpr int jitter = 180;
    int count = 0;
    Acceleration first{}, sum{}, zero{};
    float horizontal_x = 0, horizontal_y = 0;

public:
    bool ready() const { return count == samples; }
    void missed() { if (!ready()) count = 0; }

    void observe(Acceleration a, bool use_y_axis) {
        if (ready()) return;
        const float gravity2 = float(a.x) * a.x + float(a.y) * a.y + float(a.z) * a.z;
        if (gravity2 < 3400.f * 3400.f || gravity2 > 4800.f * 4800.f) {
            missed();
            return;
        }
        if (count == 0 || std::abs(a.x-first.x) > jitter ||
            std::abs(a.y-first.y) > jitter || std::abs(a.z-first.z) > jitter) {
            count = 0;
            first = a;
            sum = {};
        }
        sum.x += a.x;
        sum.y += a.y;
        sum.z += a.z;
        if (++count < samples) return;
        zero = {sum.x / samples, sum.y / samples, sum.z / samples};
        const float in_plane = std::sqrt(float(zero.x)*zero.x + float(zero.y)*zero.y);
        if (in_plane > 2048.f) {
            // Standing screen: sideways is perpendicular to projected gravity.
            horizontal_x = zero.y / in_plane;
            horizontal_y = -zero.x / in_plane;
        } else {
            // Nearly horizontal screen: use the user-selected sensor axis.
            horizontal_x = use_y_axis ? 0.f : 1.f;
            horizontal_y = use_y_axis ? 1.f : 0.f;
        }
    }

    int offset_x(Acceleration a) const { return a.x - zero.x; }
    int offset_y(Acceleration a) const { return a.y - zero.y; }

    int wind(Acceleration a, int sign) const {
        if (!ready()) return 0;
        const float sideways = offset_x(a) * horizontal_x + offset_y(a) * horizontal_y;
        return std::clamp(int(sideways * sign / 192.f), -24, 24);
    }
};
