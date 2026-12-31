// Screen drawing for the HU-087 watch (128x64, one bit per pixel).
// Plain C++ with no ESP-IDF dependency, so it can be rendered on a computer too.
#pragma once
#include <cstdint>
#include <string>

namespace hu087 {

struct Canvas {
    uint8_t px[128 * 64];
    void Clear();
};

struct ClockTime {
    uint32_t anim_ms;  // free running, drives animations
    int hour, minute, second, ms;
    int day, weekday, month;  // weekday 0 = Sunday, month 0 = January
};

constexpr int kThemeCount = 14;
const char* ThemeName(int theme);
// Matches "moon dial", "Moon Dial", "3", "default". Returns -1 if unknown.
int FindTheme(const std::string& name);

// The idle screen: top bar plus the chosen watch face.
void DrawClock(Canvas& c, int theme, const ClockTime& t, int wifi_bars);
// Robot face frame (SSD1306 page format) with an optional caption underneath.
void DrawFaceScreen(Canvas& c, const uint8_t* face_fb, const std::string& caption,
                    uint32_t caption_age_ms);
// Set-up, activation and error messages.
void DrawTextScreen(Canvas& c, const std::string& title, const std::string& text,
                    uint32_t age_ms);
// A short banner along the bottom, such as the theme name.
void DrawBanner(Canvas& c, const std::string& text);
// Reduces a UTF-8 string to the characters the small font can draw.
std::string ToAscii(const char* utf8);
// SSD1306 page format: out[(y / 8) * 128 + x], bit y % 8.
void ToPages(const Canvas& c, uint8_t out[1024]);

}  // namespace hu087
