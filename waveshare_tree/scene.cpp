#include "scene.hpp"
#include "settings.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace scene {
namespace {
uint8_t background[size][size], frame[size][size];
uint16_t palette[128];
struct Flake {
    int x4, y4, speed;
};
std::array<Flake, settings::snowflakes> flakes{};
unsigned tick = 0;

uint16_t rgb565(unsigned rgb) {
    return ((rgb >> 8) & 0xf800) | ((rgb >> 5) & 0x7e0) | ((rgb >> 3) & 31);
}
unsigned blend(unsigned a, unsigned b, int weight) {
    unsigned out = 0;
    for (int shift : {0, 8, 16}) {
        int p = (a >> shift) & 255, q = (b >> shift) & 255;
        out |= unsigned(p + (q - p) * weight / 255) << shift;
    }
    return out;
}
void dot(int x, int y, int c) {
    if (unsigned(x) < size && unsigned(y) < size)
        background[y][x] = c;
}
void span(int x, int y, int end, int c) {
    x = std::max(0, x);
    end = std::min(size - 1, end);
    if (unsigned(y) < size && end >= x)
        std::memset(&background[y][x], c, end - x + 1);
}
void disk(int x, int y, int r, int c) {
    for (int dy = -r; dy <= r; ++dy) {
        int dx = int(std::sqrt(float(r * r - dy * dy)));
        span(x - dx, y + dy, x + dx, c);
    }
}
void line(int x, int y, int x1, int y1, int c) {
    int dx = std::abs(x1 - x), dy = -std::abs(y1 - y);
    int sx = x < x1 ? 1 : -1, sy = y < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
        dot(x, y, c);
        if (x == x1 && y == y1)
            return;
        int twice = 2 * err;
        if (twice >= dy) {
            err += dy;
            x += sx;
        }
        if (twice <= dx) {
            err += dx;
            y += sy;
        }
    }
}
void fir(int x, int top, int height, int width, int c) {
    for (int dy = 0; dy <= height; ++dy) {
        int half = width * dy / height;
        span(x - half, top + dy, x + half, c);
    }
}
void landscape() {
    for (int y = 0; y < size; ++y)
        span(0, y, size - 1, 64 + std::min(31, y / 6));
    for (int i = 0; i < 80; ++i)
        dot((i * 61 + 13) % size, (i * 43 + 9) % 152, 8);
    disk(177, 64, 13, 13);
    for (int dy = -13; dy <= 13; ++dy) {
        int width = int(std::sqrt(float(169 - dy * dy)));
        span(183 - width, 60 + dy, 183 + width, 64 + (60 + dy) / 6);
    }
    for (int i = 0; i < 28; ++i) {
        int x = (i * 19) % 250 - 5, h = 20 + (i * 11) % 25;
        fir(x, 183 - h, h, h / 4, 2 + i % 2);
    }
    for (int x = 0; x < size; ++x) {
        int far = 180 + int(5 * std::sin(x / 32.0f));
        int near = 199 + int(4 * std::sin(x / 40.0f));
        for (int y = far; y < size; ++y)
            dot(x, y, y < near ? 6 : 7);
    }
}
void tree() {
    for (int y = 161; y < 202; ++y)
        span(116, y, 124, 9);
    const int tiers[][3] = {{117, 182, 65}, {99, 161, 56}, {80, 139, 46},
                            {65, 117, 35},  {49, 96, 24},  {34, 71, 14}};
    for (const auto &tier : tiers) {
        int h = tier[1] - tier[0], half = tier[2];
        for (int dy = 0; dy <= h; ++dy) {
            int w = half * dy / h;
            span(120 - w, tier[0] + dy, 120 + w, 4);
            span(120 - w, tier[0] + dy, 120 - w / 8, 5);
        }
        for (int i = 3; i <= 10; ++i) {
            int w = half * i / 10, y = tier[0] + h * i / 10;
            for (int side : {-1, 1}) {
                line(120 + side * w / 6, y - h / 6, 120 + side * w, y, side < 0 ? 10 : 5);
                line(120 + side * w / 2, y - 2, 120 + side * (w + 2), y - 1, 10);
            }
        }
    }
    const int garlands[][3] = {
        {110, 131, 62}, {98, 141, 84}, {87, 151, 108}, {76, 160, 133}, {67, 172, 156}};
    int lamp = 0;
    for (const auto &arc : garlands) {
        int w = arc[1] - arc[0];
        for (int dx = 0; dx <= w; ++dx) {
            int y = arc[2] + 4 * (5 + w / 15) * dx * (w - dx) / (w * w) - 4 * dx / w;
            dot(arc[0] + dx, y, 11);
        }
        for (int dx = 3; dx < w; dx += 9) {
            int y = arc[2] + 4 * (5 + w / 15) * dx * (w - dx) / (w * w) - 4 * dx / w;
            disk(arc[0] + dx, y, 2, 40 + lamp++ % 10);
        }
    }
    const int toys[][3] = {{113, 99, 15},  {125, 80, 14}, {103, 127, 14}, {131, 130, 15},
                           {147, 146, 14}, {91, 149, 13}, {117, 155, 14}, {80, 172, 15},
                           {136, 173, 13}, {157, 169, 15}};
    for (const auto &t : toys) {
        disk(t[0], t[1], 3, t[2]);
        dot(t[0] - 1, t[1] - 1, 12);
    }
    // Сканы пятиконечной звезды по контуру.
    const int sx[] = {120, 123, 133, 126, 128, 120, 112, 114, 107, 117};
    const int sy[] = {20, 29, 30, 36, 45, 40, 45, 36, 30, 29};
    for (int y = 20; y <= 45; ++y) {
        int hits[10], n = 0;
        for (int i = 0; i < 10; ++i) {
            int j = (i + 1) % 10;
            if ((sy[i] > y) != (sy[j] > y))
                hits[n++] = sx[i] + (y - sy[i]) * (sx[j] - sx[i]) / (sy[j] - sy[i]);
        }
        std::sort(hits, hits + n);
        for (int i = 0; i + 1 < n; i += 2)
            span(hits[i], y, hits[i + 1], 13);
    }
    line(120, 22, 120, 34, 12);
}
} // namespace
void init() {
    const unsigned colors[] = {0,        0x325671, 0x386479, 0x224557, 0x16483f, 0x277057,
                               0xaacbcc, 0xe5eee0, 0xb9d7dc, 0x91644c, 0x479077, 0xc99656,
                               0xfff3cf, 0xffcb70, 0xd95650, 0x71b9c3};
    for (unsigned i = 0; i < sizeof(colors) / sizeof(colors[0]); ++i)
        palette[i] = rgb565(colors[i]);
    for (int i = 0; i < 32; ++i)
        palette[64 + i] = rgb565(blend(0x101b35, 0x54818d, i * 255 / 31));
    landscape();
    tree();
    for (size_t i = 0; i < flakes.size(); ++i)
        flakes[i] = {int((i * 149 + 37) % 960), int((i * 271 + 91) % 960), int(3 + (i * 7) % 9)};
    tick = 0;
}
void advance(int wind) {
    const unsigned hues[] = {0xffd474, 0xf37a67, 0x9de5dd, 0xffbd74, 0xfbe6a2};
    const int pulse[] = {54, 60, 75, 96, 122, 152, 186, 218, 243, 255, 246, 224, 194, 157, 111, 76};
    for (int i = 0; i < 10; ++i)
        palette[40 + i] = rgb565(blend(0x775345, hues[i % 5], pulse[(tick / 2 + i * 5) % 16]));
    std::memcpy(frame, background, sizeof(frame));
    for (size_t i = 0; i < flakes.size(); ++i) {
        auto &f = flakes[i];
        f.x4 = (f.x4 + 960 + wind) % 960;
        f.y4 = (f.y4 + f.speed) % 960;
        int x = f.x4 / 4, y = f.y4 / 4;
        frame[y][x] = f.speed > 8 ? 12 : 8;
        if (f.speed > 8 && y + 1 < size)
            frame[y + 1][x] = 12;
    }
    ++tick;
}
void tilt_indicator(bool sample_ok, bool ready, int offset_x, int offset_y) {
    // Fixed overlay: two axes and a movable marker, or a red cross on I2C failure.
    constexpr int center = 120, radius = 30;
    for (int dy = -radius; dy <= radius; ++dy) {
        auto *row = frame[center + dy] + center;
        std::fill(row - radius, row + radius + 1, 1);
        if (sample_ok) {
            row[0] = 8;
            if (dy == 0)
                std::fill(row - radius, row + radius + 1, 8);
        } else {
            row[dy] = row[-dy] = 14;
        }
    }
    if (sample_ok && !ready) {
        std::fill(frame[center] + center - 8, frame[center] + center + 9, 13);
    } else if (sample_ok) {
        const int x = center + std::clamp(offset_x / 146, -27, 27);
        const int y = center + std::clamp(offset_y / 146, -27, 27);
        for (int dy = -3; dy <= 3; ++dy)
            std::fill(frame[y + dy] + x - 3, frame[y + dy] + x + 4, 13);
    }
}
void row(int y, uint8_t *bytes) {
    for (int x = 0; x < size; ++x) {
        uint16_t rgb = palette[frame[y][x]];
        *bytes++ = uint8_t(rgb >> 8);
        *bytes++ = uint8_t(rgb);
    }
}
} // namespace scene
