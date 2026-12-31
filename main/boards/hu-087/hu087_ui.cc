#include "hu087_ui.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "hu087_fonts.h"

namespace hu087 {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr int W = 128, H = 64;

// Classic 5x7 font, one byte per column, bit 0 on top, characters 0x20..0x7E.
const uint8_t kSmall[95][5] = {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
    {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x08,0x2A,0x1C,0x2A,0x08},{0x08,0x08,0x3E,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
    {0x00,0x08,0x14,0x22,0x41},{0x14,0x14,0x14,0x14,0x14},{0x41,0x22,0x14,0x08,0x00},{0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
    {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},
    {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
    {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
    {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
    {0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x00,0x7F,0x41,0x41},
    {0x02,0x04,0x08,0x10,0x20},{0x41,0x41,0x7F,0x00,0x00},{0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x08,0x14,0x54,0x54,0x3C},
    {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},{0x00,0x7F,0x10,0x28,0x44},
    {0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},{0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},
    {0x7C,0x14,0x14,0x14,0x08},{0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},
    {0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},
    {0x00,0x00,0x7F,0x00,0x00},{0x00,0x41,0x36,0x08,0x00},{0x08,0x04,0x08,0x10,0x08}};

const char* const kDays[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* const kMonths[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                 "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

// ---------------------------------------------------------------- primitives
int Round(double v) { return static_cast<int>(std::floor(v + 0.5)); }
double Rad(double deg) { return deg * kPi / 180.0; }
double Rnd(double n) {
    double s = std::sin(n * 127.1) * 43758.5453;
    return s - std::floor(s);
}

// v: 0 off, 1 on, 2 invert
void Px(Canvas& c, int x, int y, int v = 1) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    uint8_t& p = c.px[y * W + x];
    p = v == 2 ? !p : v;
}
void Box(Canvas& c, int x, int y, int w, int h, int v = 1) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) Px(c, x + i, y + j, v);
}
void Frame(Canvas& c, int x, int y, int w, int h) {
    Box(c, x, y, w, 1);
    Box(c, x, y + h - 1, w, 1);
    Box(c, x, y, 1, h);
    Box(c, x + w - 1, y, 1, h);
}
void Line(Canvas& c, double x0, double y0, double x1, double y1, int t = 1) {
    int n = static_cast<int>(std::ceil(std::hypot(x1 - x0, y1 - y0) * 2));
    if (n < 1) n = 1;
    for (int i = 0; i <= n; i++) {
        double x = x0 + (x1 - x0) * i / n, y = y0 + (y1 - y0) * i / n;
        if (t > 1)
            Box(c, Round(x - t / 2.0 + .5), Round(y - t / 2.0 + .5), t, t);
        else
            Px(c, Round(x), Round(y));
    }
}
void Ring(Canvas& c, double cx, double cy, double r) {
    for (int a = 0; a < 360; a++) Px(c, Round(cx + r * std::cos(Rad(a))), Round(cy + r * std::sin(Rad(a))));
}
// Angles in degrees, 0 at twelve o'clock, clockwise.
void Arc(Canvas& c, double cx, double cy, double r, double a0, double a1) {
    for (double a = a0; a <= a1; a += 1)
        Px(c, Round(cx + r * std::sin(Rad(a))), Round(cy - r * std::cos(Rad(a))));
}
void Disc(Canvas& c, int cx, int cy, int r, int v = 1) {
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x * x + y * y <= r * r + r * .6) Px(c, cx + x, cy + y, v);
}
int TextWidth(const std::string& s, int k = 1) { return (static_cast<int>(s.size()) * 6 - 1) * k; }
void Text(Canvas& c, const std::string& s, int x, int y, int k = 1, int v = 1) {
    for (unsigned char ch : s) {
        if (ch >= 0x20 && ch <= 0x7E) {
            const uint8_t* g = kSmall[ch - 0x20];
            for (int i = 0; i < 5; i++)
                for (int j = 0; j < 7; j++)
                    if (g[i] >> j & 1) Box(c, x + i * k, y + j * k, k, k, v);
        }
        x += 6 * k;
    }
}

const Glyph& GlyphFor(const DigitFont& f, char ch) { return f.g[ch == ':' ? 10 : ch - '0']; }
int NumWidth(const std::string& s, const DigitFont& f) {
    int w = -2;
    for (char ch : s) w += GlyphFor(f, ch).w + (ch == ':' ? 4 : 2);
    return w + (s.find(':') != std::string::npos ? 2 : 0);
}
// Big digits centred on (cx, cy).
void Num(Canvas& c, const std::string& s, int cx, double cy, const DigitFont& f, int v = 1) {
    int x = Round(cx - NumWidth(s, f) / 2.0), y = Round(cy - f.h / 2.0);
    for (char ch : s) {
        const Glyph& g = GlyphFor(f, ch);
        if (ch == ':') x += 2;
        for (int i = 0; i < g.w * f.h; i++)
            if (g.bits[i >> 3] & (0x80 >> (i & 7))) Px(c, x + i % g.w, y + i / g.w, v);
        x += g.w + (ch == ':' ? 4 : 2);
    }
}

std::string Two(int v) {
    char b[8];
    snprintf(b, sizeof(b), "%02d", v % 100);
    return b;
}
std::string Hm(const ClockTime& t) { return Two(t.hour) + ":" + Two(t.minute); }
std::string Date(const ClockTime& t) { return std::to_string(t.day) + " " + kMonths[t.month % 12]; }
const char* Day(const ClockTime& t) { return kDays[t.weekday % 7]; }

// ------------------------------------------------------------- shared pieces
bool IsDay(const ClockTime& t) { return t.hour >= 6 && t.hour < 18; }
// Position of the sun (day) or moon (night) through its half of the day, 0..1.
double OrbitPos(const ClockTime& t) {
    return (t.hour + t.minute / 60.0 + (IsDay(t) ? -6 : t.hour >= 18 ? -18 : 6)) / 12.0;
}
// Sun when day is true, crescent moon otherwise.
void Orb(Canvas& c, int mx, int my, int r, bool day) {
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            bool in = x * x + y * y <= r * r + r * .6;
            bool lit = day || std::pow(x - r * .6, 2) + std::pow(y + r * .4, 2) > r * r * .75;
            if (in && lit) Px(c, mx + x, my + y);
        }
}
void Stars(Canvas& c, const ClockTime& t, int x0, int w, int y0, int h, int n) {
    for (int i = 0; i < n; i++)
        if (Rnd(i + std::floor(t.anim_ms / 700.0 + i * .3)) > .3)
            Px(c, static_cast<int>(x0 + Rnd(i * 3) * w), static_cast<int>(y0 + Rnd(i * 7) * h));
}
void Hills(Canvas& c, double a0, double b0) {
    for (int x = 0; x < W; x++) {
        double a = a0 + std::sin(x / 15.0) * 2 + std::sin(x / 6.0), b = b0 + std::sin(x / 11.0 + 2) * 2;
        for (int y = static_cast<int>(std::ceil(a)); y < H; y++) Px(c, x, y, y < b ? (x + y) % 2 : 1);
    }
}
void Card(Canvas& c, int x, int y, int w, int h) {
    Box(c, x + 2, y, w - 4, h);
    Box(c, x + 1, y + 1, w - 2, h - 2);
    Box(c, x, y + 2, w, h - 4);
}
// A flip card that folds over at the start of every minute.
void Flip(Canvas& c, const ClockTime& t, const std::string& s, int x, int y, int w, int h,
          const DigitFont& f) {
    int half = h >> 1, mid = y + half;
    Card(c, x, y, w, h);
    Num(c, s, x + (w >> 1), mid, f, 0);
    double p = t.second == 0 ? t.ms / 500.0 : 9;
    if (p < 1) {
        int k = Round(half * std::fabs(std::cos(p * kPi)));
        if (p < .5)
            Box(c, x + 1, y + 1, w - 2, half - k, 0);
        else
            Box(c, x + 1, mid + k, w - 2, half - k, 0);
    }
    Box(c, x, mid, w, 1, 0);
    Box(c, x - 1, mid - 2, 3, 5, 0);
    Box(c, x + w - 2, mid - 2, 3, 5, 0);
}
void Reel(Canvas& c, const ClockTime& t, int x, int y, int r) {
    Ring(c, x, y, r);
    Ring(c, x, y, 2);
    for (int i = 0; i < 3; i++) {
        double a = t.anim_ms / 300.0 + i * 2.094;
        Line(c, x + std::cos(a) * 3, y + std::sin(a) * 3, x + std::cos(a) * (r - 1), y + std::sin(a) * (r - 1));
    }
}
void Corners(Canvas& c) {
    const int k[4][4] = {{0, 16, 1, 1}, {127, 16, -1, 1}, {0, 63, 1, -1}, {127, 63, -1, -1}};
    for (auto& q : k)
        for (int i = 0; i < 7; i++) {
            Px(c, q[0] + i * q[2], q[1]);
            Px(c, q[0], q[1] + i * q[3]);
        }
}
void Sweep(Canvas& c, int y) {
    if (y < H)
        for (int x = 1; x < 127; x++) Px(c, x, y, 2);
}
void Hand(Canvas& c, double cx, double cy, double a, double len, int w) {
    Line(c, cx, cy, cx + std::sin(a) * len, cy - std::cos(a) * len, w);
}
void Dial(Canvas& c, int cx, int cy, int r) {
    Ring(c, cx, cy, r);
    for (int i = 0; i < 12; i++) {
        double a = i * kPi / 6;
        int k = i % 3 ? 3 : 5;
        Line(c, cx + std::sin(a) * (r - k), cy - std::cos(a) * (r - k), cx + std::sin(a) * (r - 1),
             cy - std::cos(a) * (r - 1));
    }
}
double HourAngle(const ClockTime& t) { return (t.hour % 12 + t.minute / 60.0) * kPi / 6; }
double MinuteAngle(const ClockTime& t) { return (t.minute + t.second / 60.0) * kPi / 30; }
double SecondAngle(const ClockTime& t) { return t.second * kPi / 30 + (t.ms < 90 ? .05 : 0); }
void Hands(Canvas& c, const ClockTime& t, int cx, int cy, int r) {
    Hand(c, cx, cy, HourAngle(t), r * .5, 3);
    Hand(c, cx, cy, MinuteAngle(t), r * .77, 2);
    Box(c, cx - 1, cy - 1, 4, 4);
}
// Half-circle gauge whose needle sweeps through the seconds.
void Gauge(Canvas& c, const ClockTime& t, int cx, int cy, int r, int ticks, int tick_len,
           int needle) {
    Arc(c, cx, cy, r, -90, 90);
    for (int i = 0; i <= ticks; i++) {
        double a = Rad(-90 + i * 180.0 / ticks);
        Line(c, cx + std::sin(a) * (r - tick_len), cy - std::cos(a) * (r - tick_len),
             cx + std::sin(a) * r, cy - std::cos(a) * r);
    }
    double a = Rad(-90 + (t.second + t.ms / 1000.0) * 3);
    Line(c, cx, cy, cx + std::sin(a) * needle, cy - std::cos(a) * needle, 2);
    Disc(c, cx, cy, 2);
}
void SideNumbers(Canvas& c, const ClockTime& t) {
    Num(c, Two(t.hour), 23, 31, kFontQ);
    Num(c, Two(t.minute), 105, 31, kFontQ);
}
void BigTime(Canvas& c, const ClockTime& t) {
    std::string s = Hm(t);
    Num(c, s, 64, 31, NumWidth(s, kFontX) > 112 ? kFontP : kFontX);
}
void SideBars(Canvas& c, const ClockTime& t) {
    int n = Round(46 * t.second / 60.0);
    Box(c, 1, 63 - n, 3, n);
    Box(c, 124, 63 - n, 3, n);
}

// ------------------------------------------------------------------- themes
// The main design, with a sun and clouds by day and a moon and stars by night.
void MainWithStars(Canvas& c, const ClockTime& t) {
    if (IsDay(t)) {
        const int sx = 35, sy = 20;
        Disc(c, sx, sy, 2);
        const int rays[8][2] = {{0, -4}, {3, -3}, {4, 0}, {3, 3}, {0, 4}, {-3, 3}, {-4, 0}, {-3, -3}};
        for (int i = (t.anim_ms / 500) % 2; i < 8; i += 2) Px(c, sx + rays[i][0], sy + rays[i][1]);
        for (int i = (t.anim_ms / 500 + 1) % 2; i < 8; i += 2)
            Px(c, sx + rays[i][0] * 3 / 4, sy + rays[i][1] * 3 / 4);
        const char* const cloud[5] = {"...###....", ".##...##..", "#.......#.", "#........#", ".########."};
        for (int n = 0; n < 2; n++) {
            int x = 45 + static_cast<int>((t.anim_ms / 260 + n * 27) % 54);
            for (int j = 0; j < 5; j++)
                for (int i = 0; i < 10; i++)
                    if (cloud[j][i] == '#') Px(c, x + i, 17 + j + n * 2);
        }
    } else {
        const int stars[18][2] = {{27, 17}, {44, 16}, {52, 21}, {59, 16}, {73, 22}, {84, 16},
                                  {95, 21}, {101, 17}, {29, 24}, {49, 26}, {79, 26}, {14, 62},
                                  {37, 61}, {56, 63}, {72, 61}, {90, 63}, {111, 62}, {63, 23}};
        for (int i = 0; i < 18; i++)
            if (Rnd(i + std::floor(t.anim_ms / 700.0 + i * .3)) > .25) Px(c, stars[i][0], stars[i][1]);
        Orb(c, 35, 20, 3, false);
    }
    Corners(c);
    Text(c, Day(t), 5, 18);
    std::string sec = std::to_string(t.second) + "s";
    Text(c, sec, 124 - TextWidth(sec), 18);
    Flip(c, t, Two(t.hour), 1, 28, 47, 28, kFontP);
    Flip(c, t, Two(t.minute), 80, 28, 47, 28, kFontP);
    Ring(c, 64, 41, 14);
    Box(c, 64, 28, 1, 3);
    Box(c, 64, 52, 1, 3);
    Box(c, 51, 41, 3, 1);
    Box(c, 75, 41, 3, 1);
    Hand(c, 64, 41, HourAngle(t), 7, 2);
    Hand(c, 64, 41, MinuteAngle(t), 11, 1);
    double a = t.second * kPi / 30;
    Line(c, 64 + std::sin(a) * 8, 41 - std::cos(a) * 8, 64 + std::sin(a) * 12, 41 - std::cos(a) * 12);
    Box(c, 63, 40, 3, 3);
    Box(c, 5, 58, Round(118 * t.second / 60.0), 3);
    Sweep(c, 16 + t.ms * 48 / 1000);  // one pass every second
}

void MoonDial(Canvas& c, const ClockTime& t) {
    Num(c, Two(t.hour), 22, 39, kFontQ);
    Num(c, Two(t.minute), 106, 39, kFontQ);
    Orb(c, 6, 21, 3, IsDay(t));
    if (!IsDay(t)) Stars(c, t, 12, 104, 16, 6, 9);
    Hills(c, 53, 59);
    Disc(c, 64, 37, 19, 0);
    Dial(c, 64, 37, 18);
    Hands(c, t, 64, 37, 18);
    Hand(c, 64, 37, SecondAngle(t), 15, 1);
}

void TwinDials(Canvas& c, const ClockTime& t) {
    Dial(c, 21, 40, 20);
    Hands(c, t, 21, 40, 20);
    Dial(c, 106, 40, 20);
    Hand(c, 106, 40, SecondAngle(t), 17, 1);
    Disc(c, 106, 40, 2);
    Text(c, "SEC", 98, 46);
    Num(c, Two(t.hour), 64, 28, kFontQ);
    Num(c, Two(t.minute), 64, 52, kFontQ);
    Box(c, 45, 17, 1, 46);
    Box(c, 82, 17, 1, 46);
}

void CommandGauge(Canvas& c, const ClockTime& t) {
    Corners(c);
    Gauge(c, t, 28, 46, 22, 6, 4, 16);
    Text(c, "SEC " + Two(t.second), 11, 53);
    Text(c, std::string("> ") + Day(t), 62, 19);
    if (t.ms < 500) Box(c, 104, 19, 5, 7);
    Num(c, Hm(t), 91, 39, kFontM);
    Box(c, 59, 52, 64, 1);
    std::string d = Date(t);
    Text(c, d, 91 - (TextWidth(d) >> 1), 54);
}

void DialInMiddle(Canvas& c, const ClockTime& t) {
    SideNumbers(c, t);
    Dial(c, 64, 31, 14);
    Hands(c, t, 64, 31, 14);
    Hand(c, 64, 31, SecondAngle(t), 12, 1);
}

void TerminalFrame(Canvas& c, const ClockTime& t) {
    Corners(c);
    Sweep(c, 16 + static_cast<int>((t.anim_ms / 40) % 64));
}

void SignalRoom(Canvas& c, const ClockTime& t) {
    DialInMiddle(c, t);
    for (int i = 0; i < 19; i++) {
        int h = 2 + Round(std::fabs(std::sin(t.anim_ms / 230.0 + i * 1.3) *
                                    std::sin(t.anim_ms / 410.0 + i * .7)) * 12);
        Box(c, 8 + i * 6, 63 - h, 4, h);
    }
    TerminalFrame(c, t);
}

void MidnightTape(Canvas& c, const ClockTime& t) {
    BigTime(c, t);
    Reel(c, t, 15, 55, 7);
    Reel(c, t, 112, 55, 7);
    Frame(c, 32, 48, 64, 15);
    Orb(c, 84, 53, 3, IsDay(t));
    if (!IsDay(t)) Stars(c, t, 35, 42, 50, 5, 6);
    for (int x = 33; x < 95; x++) {
        int a = Round(58 + std::sin(x / 7.0) * 2);
        for (int y = a; y < 62; y++) Px(c, x, y, y < a + 2 ? 1 : (x + y) % 2);
    }
    SideBars(c, t);
}

void TerminalHills(Canvas& c, const ClockTime& t) {
    BigTime(c, t);
    Orb(c, Round(12 + OrbitPos(t) * 104), 50, 3, IsDay(t));
    Hills(c, 55, 60);
    TerminalFrame(c, t);
}

void StationFlip(Canvas& c, const ClockTime& t) {
    Flip(c, t, Two(t.hour), 7, 17, 54, 29, kFontP);
    Flip(c, t, Two(t.minute), 67, 17, 54, 29, kFontP);
    Text(c, "SEC", 8, 52);
    Frame(c, 30, 51, 70, 9);
    Box(c, 32, 53, Round(66 * t.second / 60.0), 5);
    Text(c, Two(t.second), 108, 52);
    SideBars(c, t);
}

void TideDial(Canvas& c, const ClockTime& t) {
    DialInMiddle(c, t);
    for (int x = 8; x < 120; x++) {
        double e = std::sin((x - 8) / 112.0 * kPi);
        int y = Round(55 + std::sin(x / 8.0 + t.anim_ms / 240.0) * e * 5 +
                      std::sin(x / 3.5 - t.anim_ms / 180.0) * e * 1.5);
        Px(c, x, y);
        Px(c, x, y + 1);
    }
    Frame(c, 0, 16, 128, 48);
}

void MechaAlert(Canvas& c, const ClockTime& t) {
    int o = static_cast<int>((t.anim_ms / 90) % 12);
    for (int y = 0; y < 6; y++)
        for (int x = 0; x < W; x++) {
            if ((x + y + o) % 12 < 6) Px(c, x, 16 + y);
            if ((x - y - o + 240) % 12 < 6) Px(c, x, 63 - y);
        }
    Num(c, Hm(t), 57, 40, kFontX);
    for (int i = 0; i < 9; i++) {
        int y = Round(24 + i * 32 / 9.0);
        if (i <= 8 - t.second / 7)
            Box(c, 117, y, 9, 3);
        else
            Box(c, 117, y + 1, 9, 1);
    }
}

void TickingHands(Canvas& c, const ClockTime& t) {
    const int r = 22, cx = 24, cy = 40;
    Ring(c, cx, cy, r);
    for (int i = 0; i < 12; i++) {
        double a = i * kPi / 6;
        int k = i % 3 ? 3 : 6;
        Line(c, cx + std::sin(a) * (r - k), cy - std::cos(a) * (r - k), cx + std::sin(a) * (r - 1),
             cy - std::cos(a) * (r - 1), i % 3 ? 1 : 2);
    }
    Hand(c, cx, cy, HourAngle(t), r * .48, 3);
    Hand(c, cx, cy, MinuteAngle(t), r * .74, 2);
    Hand(c, cx, cy, SecondAngle(t), r - 3, 1);
    Box(c, cx - 1, cy - 1, 4, 4);
    Num(c, Hm(t), 93, 32, kFontM);
    Box(c, 64, 48, 58, 1);
    std::string d = std::string(Day(t)) + " " + std::to_string(t.day);
    Text(c, d, 93 - (TextWidth(d) >> 1), 53);
}

void FlipClock(Canvas& c, const ClockTime& t) {
    Flip(c, t, Two(t.hour), 2, 17, 60, 37, kFontP);
    Flip(c, t, Two(t.minute), 66, 17, 60, 37, kFontP);
    Text(c, Date(t), 3, 56);
    for (int i = 0; i < 12; i++) {
        if (i * 5 <= t.second)
            Box(c, 68 + i * 5, 57, 3, 6);
        else
            Box(c, 68 + i * 5, 62, 3, 1);
    }
}

void RadarSweep(Canvas& c, const ClockTime& t) {
    const int r = 22, cx = 24, cy = 40;
    double a = std::fmod(t.anim_ms / 12.0, 360.0);
    Ring(c, cx, cy, r);
    Ring(c, cx, cy, r >> 1);
    for (int i = -r; i <= r; i += 3) {
        Px(c, cx + i, cy);
        Px(c, cx, cy + i);
    }
    for (int k = 0; k < 40; k += 4) {
        double g = Rad(a - k);
        for (int d = 0; d < r; d += k ? 3 : 1)
            Px(c, Round(cx + std::sin(g) * d), Round(cy - std::cos(g) * d));
    }
    for (int i = 0; i < 4; i++) {
        double b = Rnd(i + t.day) * 360, d = 6 + Rnd(i * 5 + t.day) * (r - 9);
        if (std::fmod(a - b + 360, 360.0) < 110)
            Box(c, Round(cx + std::sin(Rad(b)) * d) - 1, Round(cy - std::cos(Rad(b)) * d) - 1, 3, 3);
    }
    Num(c, Hm(t), 93, 32, kFontM);
    Text(c, "SCANNING", 70, 48);
    for (int i = 0; i < 10; i++) Box(c, 70 + i * 5, 58, 3, i <= t.second / 6.0 ? 4 : 1);
}

void OrbitRings(Canvas& c, const ClockTime& t) {
    const int r = 22, cx = 24, cy = 40;
    const double radius[3] = {r, r - 7, r - 14};
    const double part[3] = {(t.hour % 12 + t.minute / 60.0) / 12, (t.minute + t.second / 60.0) / 60,
                            t.second / 60.0};
    const int width[3] = {3, 3, 2};
    for (int n = 0; n < 3; n++) {
        for (int a = 0; a < 360; a += 14) Arc(c, cx, cy, radius[n], a, a);
        for (int i = 0; i < width[n]; i++) Arc(c, cx, cy, radius[n] - i, 0, part[n] * 360);
    }
    Disc(c, cx, cy, 2);
    Num(c, Hm(t), 93, 32, kFontM);
    Box(c, 64, 48, 58, 1);
    std::string d = Date(t);
    Text(c, d, 93 - (TextWidth(d) >> 1), 53);
}

struct Theme {
    const char* name;
    void (*draw)(Canvas&, const ClockTime&);
};
const Theme kThemes[kThemeCount] = {
    {"Main with stars", MainWithStars}, {"Moon Dial", MoonDial},
    {"Twin Dials", TwinDials},          {"Command Gauge", CommandGauge},
    {"Signal Room", SignalRoom},        {"Midnight Tape", MidnightTape},
    {"Terminal Hills", TerminalHills},  {"Station Flip", StationFlip},
    {"Tide Dial", TideDial},            {"Mecha Alert", MechaAlert},
    {"Ticking Hands", TickingHands},    {"Flip Clock", FlipClock},
    {"Radar Sweep", RadarSweep},        {"Orbit Rings", OrbitRings}};

// Top bar: Wi-Fi, idle dot, date, weekday dots and a line showing how much of the day has gone.
void TopBar(Canvas& c, const ClockTime& t, int wifi_bars) {
    const int top = 3;
    for (int i = 0; i < 3; i++) {
        if (i < wifi_bars)
            Box(c, i * 2 + 1, top + 5 - i * 2, 1, 2 + i * 2);
        else
            Px(c, i * 2 + 1, top + 6);
    }
    Px(c, 7, top + 6);
    Box(c, 16, top + 2, 3, 3);
    Text(c, Date(t), 26, top);
    for (int i = 0; i < 7; i++) {
        int x = 101 + i * 4;
        if (i == t.weekday)
            Box(c, x, top + 1, 3, 5);
        else
            Box(c, x, top + 4, 3, 2);
    }
    int n = Round(W * (t.hour * 60 + t.minute) / 1440.0);
    Box(c, 0, 11, n, 1);
    for (int x = n; x < W; x += 4) Px(c, x, 11);
}

// Word wrap into lines of at most `width` characters.
std::vector<std::string> Wrap(const std::string& text, size_t width) {
    std::vector<std::string> lines;
    std::string line, word;
    auto push_word = [&]() {
        while (word.size() > width) {  // e.g. a long web address
            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }
            lines.push_back(word.substr(0, width));
            word.erase(0, width);
        }
        if (word.empty()) return;
        if (line.empty()) {
            line = word;
        } else if (line.size() + 1 + word.size() <= width) {
            line += " " + word;
        } else {
            lines.push_back(line);
            line = word;
        }
        word.clear();
    };
    for (char ch : text) {
        if (ch == ' ' || ch == '\n') {
            push_word();
            if (ch == '\n' && !line.empty()) {
                lines.push_back(line);
                line.clear();
            }
        } else {
            word += ch;
        }
    }
    push_word();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

// Draws `rows` lines, scrolling one line at a time when there are more.
void Paragraph(Canvas& c, const std::string& text, int y, int rows, int pitch, uint32_t age_ms,
               bool loop) {
    std::vector<std::string> lines = Wrap(text, 21);
    int count = static_cast<int>(lines.size());
    int first = 0;
    if (count > rows) {
        int last = count - rows;
        int step = static_cast<int>(age_ms / 1600);
        if (loop) step = step % (last + 3) - 1;  // pause at both ends, then start over
        first = std::max(0, std::min(step, last));
    }
    for (int i = 0; i < rows && first + i < count; i++) {
        const std::string& s = lines[first + i];
        Text(c, s, 64 - TextWidth(s) / 2, y + i * pitch);
    }
}

// The face frame shrunk to three quarters (96x48) to leave room for two caption lines.
void SmallFace(Canvas& c, const uint8_t* fb) {
    for (int y = 0; y < 48; y++) {
        for (int x = 0; x < 96; x++) {
            // In thirds of a source pixel, one destination pixel covers 4 x 4 units.
            int sum = 0;
            for (int sy = y * 4 / 3; sy * 3 < (y + 1) * 4; sy++) {
                int oy = std::min(sy * 3 + 3, (y + 1) * 4) - std::max(sy * 3, y * 4);
                for (int sx = x * 4 / 3; sx * 3 < (x + 1) * 4; sx++) {
                    int ox = std::min(sx * 3 + 3, (x + 1) * 4) - std::max(sx * 3, x * 4);
                    if (fb[(sy >> 3) * W + sx] >> (sy & 7) & 1) sum += ox * oy;
                }
            }
            if (sum >= 7) Px(c, 16 + x, y);
        }
    }
}

std::string Simplify(const std::string& s) {
    std::string out;
    for (unsigned char ch : s)
        if (std::isalnum(ch)) out += static_cast<char>(std::tolower(ch));
    return out;
}

}  // namespace

void Canvas::Clear() { std::memset(px, 0, sizeof(px)); }

const char* ThemeName(int theme) {
    return theme >= 0 && theme < kThemeCount ? kThemes[theme].name : kThemes[0].name;
}

int FindTheme(const std::string& name) {
    std::string want = Simplify(name);
    if (want.empty()) return -1;
    if (want == "default" || want == "reset" || want == "main" || want == "original") return 0;
    if (want.size() <= 2 && std::all_of(want.begin(), want.end(), [](char ch) { return std::isdigit(static_cast<unsigned char>(ch)); })) {
        int n = std::atoi(want.c_str());
        return n >= 1 && n <= kThemeCount ? n - 1 : -1;
    }
    for (int i = 0; i < kThemeCount; i++)
        if (Simplify(kThemes[i].name) == want) return i;
    if (want.size() >= 4)
        for (int i = 0; i < kThemeCount; i++)
            if (Simplify(kThemes[i].name).find(want) != std::string::npos) return i;
    return -1;
}

void DrawClock(Canvas& c, int theme, const ClockTime& t, int wifi_bars) {
    c.Clear();
    if (theme < 0 || theme >= kThemeCount) theme = 0;
    kThemes[theme].draw(c, t);
    TopBar(c, t, wifi_bars);
}

void DrawFaceScreen(Canvas& c, const uint8_t* face_fb, const std::string& caption,
                    uint32_t caption_age_ms) {
    c.Clear();
    if (caption.empty()) {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) c.px[y * W + x] = face_fb[(y >> 3) * W + x] >> (y & 7) & 1;
        return;
    }
    SmallFace(c, face_fb);
    Paragraph(c, caption, 49, 2, 8, caption_age_ms, false);
}

void DrawTextScreen(Canvas& c, const std::string& title, const std::string& text, uint32_t age_ms) {
    c.Clear();
    std::string head = title.substr(0, 21);
    Text(c, head, 64 - TextWidth(head) / 2, 1);
    Box(c, 0, 11, W, 1);
    Paragraph(c, text, 15, 5, 10, age_ms, true);
}

void DrawBanner(Canvas& c, const std::string& text) {
    std::string s = text.substr(0, 20);
    int w = TextWidth(s) + 8;
    Box(c, 64 - w / 2, 51, w, 13, 0);
    Frame(c, 64 - w / 2, 51, w, 13);
    Text(c, s, 64 - TextWidth(s) / 2, 54);
}

std::string ToAscii(const char* utf8) {
    std::string out;
    if (utf8 == nullptr) return out;
    const unsigned char* p = reinterpret_cast<const unsigned char*>(utf8);
    while (*p) {
        uint32_t cp = *p;
        int len = 1;
        if (cp >= 0xF0) {
            cp &= 0x07;
            len = 4;
        } else if (cp >= 0xE0) {
            cp &= 0x0F;
            len = 3;
        } else if (cp >= 0xC0) {
            cp &= 0x1F;
            len = 2;
        }
        int used = 1;
        while (used < len && (p[used] & 0xC0) == 0x80) cp = (cp << 6) | (p[used++] & 0x3F);
        p += used;
        if (cp == '\n' || (cp >= 0x20 && cp <= 0x7E)) out += static_cast<char>(cp);
        else if (cp == 0x2018 || cp == 0x2019) out += '\'';
        else if (cp == 0x201C || cp == 0x201D) out += '"';
        else if (cp == 0x2013 || cp == 0x2014) out += '-';
        else if (cp == 0x2026) out += "...";
        else if (cp == 0xF1) out += 'n';
        else if (cp == 0xD1) out += 'N';
        else if (cp >= 0xE0 && cp <= 0xFC) {
            const char* plain = "aaaaaaaceeeeiiiidnooooo ouuuu";
            out += plain[cp - 0xE0];
        }
        // Anything else (emoji and other scripts) is left out.
    }
    return out;
}

void ToPages(const Canvas& c, uint8_t out[1024]) {
    std::memset(out, 0, 1024);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (c.px[y * W + x]) out[(y >> 3) * W + x] |= 1 << (y & 7);
}

}  // namespace hu087
