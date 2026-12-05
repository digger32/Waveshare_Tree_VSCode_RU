#include "scene.hpp"
#include "tilt.hpp"
#include "settings.hpp"
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/pwm.h"
#include "hardware/spi.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace {
constexpr uint dc = 8, cs = 9, clk = 10, mosi = 11, rst = 12, bl = 25;
constexpr uint sda = 6, scl = 7;
void output(uint pin, bool high) {
    gpio_init(pin);
    gpio_put(pin, high);
    gpio_set_dir(pin, GPIO_OUT);
}
void cmd(uint8_t op, const uint8_t *data = nullptr, size_t n = 0) {
    gpio_put(cs, 0);
    gpio_put(dc, 0);
    spi_write_blocking(spi1, &op, 1);
    gpio_put(dc, 1);
    if (n)
        spi_write_blocking(spi1, data, n);
    gpio_put(cs, 1);
}
struct Reg {
    uint8_t op, n, v[12];
};
// GC9A01A: controller setup, gamma curves and scan timing.
constexpr Reg init_table[] = {
    {0xef, 0, {}},
    {0xeb, 1, {0x14}},
    {0xfe, 0, {}},
    {0xef, 0, {}},
    {0xeb, 1, {0x14}},
    {0x84, 1, {0x40}},
    {0x85, 1, {0xff}},
    {0x86, 1, {0xff}},
    {0x87, 1, {0xff}},
    {0x88, 1, {10}},
    {0x89, 1, {0x21}},
    {0x8a, 1, {0}},
    {0x8b, 1, {0x80}},
    {0x8c, 1, {1}},
    {0x8d, 1, {1}},
    {0x8e, 1, {0xff}},
    {0x8f, 1, {0xff}},
    {0xb6, 2, {0, 0}},
    {0x3a, 1, {0x55}},
    {0x90, 4, {8, 8, 8, 8}},
    {0xbd, 1, {6}},
    {0xbc, 1, {0}},
    {0xff, 3, {0x60, 1, 4}},
    {0xc3, 1, {0x13}},
    {0xc4, 1, {0x13}},
    {0xc9, 1, {0x22}},
    {0xbe, 1, {0x11}},
    {0xe1, 2, {0x10, 0x0e}},
    {0xdf, 3, {0x21, 0x0c, 2}},
    {0xf0, 6, {0x45, 9, 8, 8, 0x26, 0x2a}},
    {0xf1, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6f}},
    {0xf2, 6, {0x45, 9, 8, 8, 0x26, 0x2a}},
    {0xf3, 6, {0x43, 0x70, 0x72, 0x36, 0x37, 0x6f}},
    {0xed, 2, {0x1b, 0x0b}},
    {0xae, 1, {0x77}},
    {0xcd, 1, {0x63}},
    {0x70, 9, {7, 7, 4, 0x0e, 0x0f, 9, 7, 8, 3}},
    {0xe8, 1, {0x34}},
    {0x62, 12, {0x18, 0x0d, 0x71, 0xed, 0x70, 0x70, 0x18, 0x0f, 0x71, 0xef, 0x70, 0x70}},
    {0x63, 12, {0x18, 0x11, 0x71, 0xf1, 0x70, 0x70, 0x18, 0x13, 0x71, 0xf3, 0x70, 0x70}},
    {0x64, 7, {0x28, 0x29, 0xf1, 1, 0xf1, 0, 7}},
    {0x66, 10, {0x3c, 0, 0xcd, 0x67, 0x45, 0x45, 0x10, 0, 0, 0}},
    {0x67, 10, {0, 0x3c, 0, 0, 0, 1, 0x54, 0x10, 0x32, 0x98}},
    {0x74, 7, {0x10, 0x85, 0x80, 0, 0, 0x4e, 0}},
    {0x98, 2, {0x3e, 7}},
    {0x35, 1, {0}},
    {0x21, 0, {}}};
void lcd_init() {
    output(bl, false);
    output(cs, true);
    output(dc, true);
    output(rst, true);
    spi_init(spi1, 40000000);
    gpio_set_function(clk, GPIO_FUNC_SPI);
    gpio_set_function(mosi, GPIO_FUNC_SPI);
    sleep_ms(20);
    gpio_put(rst, 0);
    sleep_ms(50);
    gpio_put(rst, 1);
    sleep_ms(150);
    for (const Reg &r : init_table)
        cmd(r.op, r.v, r.n);
    constexpr uint8_t orientations[] = {0x48, 0x28, 0x88, 0xe8};
    cmd(0x36, &orientations[settings::rotation / 90], 1);
    cmd(0x11);
    sleep_ms(150);
    cmd(0x29);
    sleep_ms(50);
}
void show_frame() {
    constexpr uint8_t range[] = {0, 0, 0, 239};
    cmd(0x2a, range, 4);
    cmd(0x2b, range, 4);
    uint8_t op = 0x2c;
    gpio_put(cs, 0);
    gpio_put(dc, 0);
    spi_write_blocking(spi1, &op, 1);
    gpio_put(dc, 1);
    uint8_t bytes[scene::size * 2];
    for (int y = 0; y < scene::size; ++y) {
        scene::row(y, bytes);
        spi_write_blocking(spi1, bytes, sizeof(bytes));
    }
    gpio_put(cs, 1);
}
bool read_reg(uint8_t addr, uint8_t reg, uint8_t *bytes, size_t n) {
    return i2c_write_timeout_us(i2c1, addr, &reg, 1, true, 5000) == 1 &&
           i2c_read_timeout_us(i2c1, addr, bytes, n, false, 5000) == int(n);
}
void init_motion_bus() {
    i2c_init(i2c1, 400000);
    for (uint pin : {sda, scl}) {
        gpio_set_function(pin, GPIO_FUNC_I2C);
        gpio_pull_up(pin);
    }
}

int find_motion_sensor() {
    // QMI8658 setup and byte order used by the Waveshare C demo for this board.
    constexpr uint8_t config[][2] = {
        {0x08, 0x00}, // Disable sensor channels while configuring them
        {0x02, 0x60}, // CTRL1, as in the board demo, with address increment
        {0x03, 0x23}, // Accelerometer: +/-8 g, 1000 Hz, 4096 counts per g
        {0x06, 0x00}, // CTRL5: default bandwidth
        {0x08, 0x01}, // Enable the accelerometer
    };
    for (uint8_t addr : {0x6a, 0x6b}) {
        uint8_t id = 0;
        if (!read_reg(addr, 0x00, &id, 1) || id != 0x05)
            continue;
        bool configured = true;
        for (const auto &pair : config) {
            if (i2c_write_timeout_us(i2c1, addr, pair, 2, false, 5000) != 2) {
                configured = false;
                break;
            }
        }
        if (configured) {
            sleep_ms(35);
            return addr;
        }
    }
    return 0;
}

struct Motion {
    int address = 0;
    absolute_time_t retry_at{};
    Acceleration acceleration{};
};

int axis_value(const uint8_t *bytes) {
    int value = bytes[0] | (int(bytes[1]) << 8);
    return value >= 32768 ? value - 65536 : value;
}

bool sample_motion(Motion &motion) {
    if (!motion.address) {
        if (!time_reached(motion.retry_at))
            return false;
        motion.address = find_motion_sensor();
    }
    uint8_t bytes[6];
    if (motion.address && read_reg(motion.address, 0x35, bytes, sizeof(bytes))) {
        motion.acceleration = {axis_value(bytes), axis_value(bytes + 2), axis_value(bytes + 4)};
        return true;
    }
    motion.address = 0;
    motion.retry_at = make_timeout_time_ms(1000);
    return false;
}

} // namespace
int main() {
    lcd_init();
    scene::init();
    Motion motion;
    TiltReference neutral;
    if (settings::tilt || settings::tilt_diagnostics)
        init_motion_bus();
    scene::advance(0);
    show_frame();
    uint slice = pwm_gpio_to_slice_num(bl);
    pwm_set_wrap(slice, 999);
    pwm_set_gpio_level(bl, settings::brightness * 10);
    pwm_set_enabled(slice, true);
    gpio_set_function(bl, GPIO_FUNC_PWM);
    while (true) {
        auto deadline = make_timeout_time_ms(70);
        bool sample_ok = (settings::tilt || settings::tilt_diagnostics) && sample_motion(motion);
        if (sample_ok)
            neutral.observe(motion.acceleration, settings::use_y_axis);
        else
            neutral.missed();
        scene::advance(settings::tilt && sample_ok ? neutral.wind(motion.acceleration, settings::wind_sign) : 0);
        if (settings::tilt_diagnostics)
            scene::tilt_indicator(sample_ok, neutral.ready(),
                                  neutral.offset_x(motion.acceleration), neutral.offset_y(motion.acceleration));
        show_frame();
        sleep_until(deadline);
    }
}
