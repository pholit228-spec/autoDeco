#include "Model.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>

namespace deco {

// ---------------------------------------------------------------------------
//  Styles
// ---------------------------------------------------------------------------

char const* patternName(int i) {
    static char const* n[kPatternCount] = {"Plate", "Brick", "Circuit", "Stripes", "Checker", "Dots", "Bars"};
    return n[std::clamp(i, 0, kPatternCount - 1)];
}

// name, description, pattern, fill, plate, accent, glow, shadow, light, bg, ground
static std::vector<StyleDef> const kStyles = {
    {"Modern",    "Modern: Clean slate plates & thin edge lines",       Pattern::Plate,
        {28, 30, 38},  {46, 50, 64},  {200, 210, 230}, {140, 160, 220}, {16, 17, 22},  {90, 98, 120},   {12, 13, 18},  {20, 22, 30}},
    {"Tech",      "Tech: Cobalt plates, double bevel & conduit nodes",  Pattern::Circuit,
        {10, 26, 48},  {18, 52, 92},  {70, 200, 255},  {60, 170, 255},  {6, 14, 28},   {120, 220, 255}, {6, 12, 24},   {10, 24, 44}},
    {"Hell",      "Hell: Scorched stripes & ember seams",               Pattern::Stripes,
        {40, 8, 8},    {80, 16, 12},  {255, 90, 30},   {255, 60, 20},   {20, 4, 4},    {255, 150, 60},  {18, 3, 3},    {30, 6, 6}},
    {"Cyber",     "Cyber: Violet circuits with magenta traces",         Pattern::Circuit,
        {16, 10, 36},  {34, 18, 72},  {255, 60, 220},  {200, 60, 255},  {8, 5, 20},    {80, 255, 240},  {8, 4, 20},    {20, 10, 44}},
    {"Void",      "Void: Black plates with violet rivets",              Pattern::Dots,
        {6, 6, 10},    {14, 14, 24},  {150, 130, 255}, {110, 90, 220},  {2, 2, 4},     {70, 60, 120},   {2, 2, 6},     {8, 8, 14}},
    {"Abyssal",   "Abyssal: Deep-sea stripes & teal glow",              Pattern::Stripes,
        {4, 22, 30},   {8, 50, 64},   {60, 230, 200},  {40, 200, 180},  {2, 10, 16},   {140, 255, 230}, {2, 10, 16},   {4, 24, 32}},
    {"Glow",      "Glow: Dark plates with bright edge light",           Pattern::Plate,
        {14, 14, 14},  {28, 28, 28},  {255, 255, 255}, {255, 240, 180}, {6, 6, 6},      {255, 255, 255}, {6, 6, 6},     {14, 14, 14}},
    {"Circuit",   "Circuit: Green PCB traces & solder nodes",           Pattern::Circuit,
        {8, 40, 24},   {14, 72, 40},  {90, 255, 140},  {60, 230, 120},  {4, 20, 12},   {190, 255, 210}, {4, 18, 10},   {8, 34, 20}},
    {"Moonlit",   "Moonlit: Blue checker tiles & pale highlights",      Pattern::Checker,
        {30, 34, 60},  {52, 60, 100}, {210, 225, 255}, {170, 190, 255}, {16, 18, 36},  {240, 245, 255}, {10, 12, 30},  {22, 26, 50}},
    {"Skyline",   "Skyline: Night-city bars with amber windows",        Pattern::Bars,
        {24, 24, 34},  {44, 46, 64},  {255, 200, 90},  {255, 170, 60},  {12, 12, 18},  {255, 230, 160}, {14, 16, 30},  {26, 28, 44}},
    {"Fortress",  "Fortress: Running-bond masonry & crenellations",     Pattern::Brick,
        {70, 64, 58},  {108, 100, 92},{230, 220, 190}, {255, 240, 200}, {44, 40, 36},   {150, 140, 128}, {12, 12, 14},  {30, 28, 26}},
    {"Frost",     "Frost: Icy checker plates",                          Pattern::Checker,
        {150, 190, 220},{190, 225, 245},{255, 255, 255},{200, 240, 255},{100, 140, 175},{255, 255, 255}, {30, 50, 80},   {60, 90, 125}},
    {"Voltage",   "Voltage: Yellow conduits on dark metal",             Pattern::Circuit,
        {28, 26, 6},   {60, 56, 10},  {255, 240, 40},  {255, 230, 30},  {14, 13, 2},    {255, 255, 150}, {10, 10, 2},   {30, 28, 6}},
    {"Candy",     "Candy: Pink plates with sugar dots",                 Pattern::Dots,
        {255, 170, 210},{255, 205, 230},{255, 255, 255},{255, 190, 225},{210, 110, 160},{255, 255, 255}, {70, 30, 60},   {120, 60, 100}},
    {"Neon",      "Neon: Dark bands with neon seams",                   Pattern::Stripes,
        {6, 6, 16},    {14, 12, 34},  {60, 255, 170},  {60, 255, 170},  {3, 3, 8},      {255, 70, 200},  {3, 3, 10},    {8, 8, 22}},
    {"Nightmare", "Nightmare: Purple grates & haunted light",           Pattern::Bars,
        {24, 6, 32},   {50, 12, 66},  {190, 60, 255},  {160, 40, 220},  {12, 3, 16},    {255, 120, 255}, {10, 2, 14},   {22, 6, 30}},
    {"Reactor",   "Reactor: Toxic-green circuits",                      Pattern::Circuit,
        {14, 28, 10},  {30, 60, 18},  {140, 255, 40},  {120, 255, 30},  {7, 14, 5},     {220, 255, 120}, {5, 10, 4},    {14, 28, 10}},
    {"Gilded",    "Gilded: Gold framed panels",                         Pattern::Plate,
        {46, 36, 10},  {110, 86, 24}, {255, 215, 90},  {255, 200, 60},  {24, 18, 4},    {255, 240, 170}, {16, 12, 4},   {40, 30, 8}},
    {"Stone",     "Stone: Grey masonry",                                Pattern::Brick,
        {50, 50, 52},  {88, 88, 92},  {190, 190, 196}, {210, 210, 220}, {30, 30, 32},   {130, 130, 136}, {16, 16, 18},  {36, 36, 38}},
    {"Solar",     "Solar: Amber stripes & sun flares",                  Pattern::Stripes,
        {60, 34, 6},   {130, 76, 12}, {255, 190, 50},  {255, 170, 30},  {30, 16, 2},    {255, 230, 120}, {26, 12, 2},   {60, 34, 6}},
    {"Inferno",   "Inferno: Burning brick wall",                        Pattern::Brick,
        {50, 12, 6},   {110, 30, 14}, {255, 120, 30},  {255, 90, 20},   {24, 6, 3},     {255, 190, 80},  {20, 4, 2},    {44, 10, 5}},
    {"Thorn",     "Thorn: Overgrown green bars",                        Pattern::Bars,
        {14, 32, 12},  {28, 64, 22},  {120, 220, 70},  {90, 200, 50},   {7, 16, 6},     {200, 255, 150}, {6, 14, 5},    {16, 34, 14}},
};

std::vector<StyleDef> const& allStyles() { return kStyles; }

static RGB const kCustom[kCustomCount] = {
    {255, 255, 255}, {255, 60, 60},  {255, 150, 40}, {255, 230, 60},
    {150, 255, 70},  {60, 230, 110}, {60, 230, 230}, {70, 130, 255},
    {160, 90, 255},  {255, 100, 200},{255, 200, 60}, {150, 150, 160},
};
static char const* const kCustomNames[kCustomCount] = {
    "White", "Red", "Orange", "Yellow", "Lime", "Green", "Cyan", "Blue", "Purple", "Pink", "Gold", "Grey",
};
RGB customColor(int i) { return kCustom[std::clamp(i, 0, kCustomCount - 1)]; }
char const* customColorName(int i) { return kCustomNames[std::clamp(i, 0, kCustomCount - 1)]; }

static RGB mix(RGB a, RGB b, float t) {
    auto m = [&](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::clamp(std::lround(x + (y - x) * t), 0L, 255L));
    };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b)};
}

Pattern resolvePattern(Config const& cfg) {
    if (cfg.pattern > 0) return static_cast<Pattern>(std::clamp(cfg.pattern - 1, 0, kPatternCount - 1));
    int s = std::clamp(cfg.style, 0, static_cast<int>(kStyles.size()) - 1);
    return kStyles[s].pattern;
}

Palette makePalette(Config const& cfg) {
    auto const& s = kStyles[std::clamp(cfg.style, 0, static_cast<int>(kStyles.size()) - 1)];
    Palette p;
    p.c[RFill] = s.fill;
    p.c[RPlate] = s.plate;
    p.c[RAccent] = s.accent;
    p.c[RGlow] = s.glow;
    p.c[RShadow] = s.shadow;
    p.c[RLight] = s.light;
    p.c[RBgA] = s.bg;
    p.c[RBgB] = mix(s.bg, s.plate, 0.35f);
    p.ground = s.ground;
    if (cfg.custom >= 0) {
        RGB c = customColor(cfg.custom);
        p.c[RAccent] = c;
        p.c[RGlow] = c;
        p.c[RLight] = mix(c, {255, 255, 255}, 0.5f);
        p.c[RPlate] = mix(p.c[RPlate], c, 0.22f);
    }
    return p;
}

// ---------------------------------------------------------------------------
//  Small helpers
// ---------------------------------------------------------------------------

std::string num(double v) {
    char buf[48];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s.empty() || s == "-0") s = "0";
    return s;
}

std::map<int, std::string> parseObjectString(std::string const& str) {
    std::map<int, std::string> out;
    std::string s = str;
    auto semi = s.find(';');
    if (semi != std::string::npos) s.erase(semi);
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t c = s.find(',', start);
        if (c == std::string::npos) { parts.push_back(s.substr(start)); break; }
        parts.push_back(s.substr(start, c - start));
        start = c + 1;
    }
    for (size_t i = 0; i + 1 < parts.size(); i += 2) {
        if (parts[i].empty()) continue;
        char* end = nullptr;
        long key = std::strtol(parts[i].c_str(), &end, 10);
        if (end == parts[i].c_str()) continue;
        out[static_cast<int>(key)] = parts[i + 1];
    }
    return out;
}

// ---------------------------------------------------------------------------
//  Block decoration
// ---------------------------------------------------------------------------

namespace {

constexpr float S = 30.f;
constexpr float T = 2.5f;
constexpr float B = 2.0f;

struct Sink {
    std::vector<Prim>& out;
    Cell const* cell = nullptr;
    void rect(float x, float y, float w, float h, int fill, int line, int z) {
        Prim p;
        p.x = x; p.y = y; p.w = w; p.h = h;
        p.fill = fill; p.line = line; p.z = z;
        p.zl = cell ? cell->zl : 0;
        p.zo = cell ? cell->zo : 0;
        out.push_back(p);
    }
};

void cellPrims(Cell const& c, bool nU, bool nD, bool nL, bool nR, Config const& cfg, Pattern pat,
               std::vector<Prim>& out) {
    Sink k{out, &c};
    float x = c.x, y = c.y;
    int D = cfg.detail;
    int cover = pat == Pattern::Brick ? RShadow : RFill;

    if (cfg.hideBlocks) k.rect(x, y, S, S, cover, cover, 1);

    if (D == 0) {
        if (pat != Pattern::Brick) k.rect(x, y, S - 5, S - 5, RPlate, RShadow, 2);
    } else {
        switch (pat) {
        case Pattern::Plate:
            k.rect(x, y, S - 5, S - 5, RPlate, RShadow, 2);
            if (D >= 2) {
                k.rect(x, y, S - 14, S - 14, RShadow, RPlate, 3);
                for (int sx : {-1, 1}) for (int sy : {-1, 1})
                    k.rect(x + sx * 10.5f, y + sy * 10.5f, 3.5f, 3.5f, RLight, RLight, 4);
            }
            break;
        case Pattern::Circuit:
            k.rect(x, y, S - 5, S - 5, RPlate, RShadow, 2);
            k.rect(x, y, S, 3, RAccent, RAccent, 3);
            if (((c.gx + c.gy) & 1) == 0) {
                if (D >= 2) k.rect(x, y, 3, S, RAccent, RAccent, 3);
                k.rect(x, y, 7, 7, RLight, RAccent, 4);
            }
            break;
        case Pattern::Stripes:
            for (int r = 0; r < 3; ++r) {
                int role = ((c.gy * 3 + r) & 1) ? RPlate : RShadow;
                k.rect(x, y + (r - 1) * 9.5f, S, 7.5f, role, role, 2);
            }
            if (D >= 2) k.rect(x, y, S, 1.5f, RAccent, RAccent, 3);
            break;
        case Pattern::Checker:
            for (int sx = 0; sx < 2; ++sx) for (int sy = 0; sy < 2; ++sy) {
                int role = (((c.gx * 2 + sx) + (c.gy * 2 + sy)) & 1) ? RPlate : RShadow;
                k.rect(x + (sx ? 7.5f : -7.5f), y + (sy ? 7.5f : -7.5f), 14.5f, 14.5f, role, role, 2);
            }
            if (D >= 2 && ((c.gx + c.gy) & 1) == 0) k.rect(x, y, 4, 4, RLight, RLight, 4);
            break;
        case Pattern::Dots:
            k.rect(x, y, S - 5, S - 5, RPlate, RShadow, 2);
            for (int sx : {-1, 1}) for (int sy : {-1, 1})
                k.rect(x + sx * 9.5f, y + sy * 9.5f, 4, 4, RLight, RShadow, 3);
            if (D >= 2) k.rect(x, y, 6, 6, RAccent, RLight, 4);
            break;
        case Pattern::Bars:
            for (int i = -1; i <= 1; ++i) k.rect(x + i * 9.5f, y, 6.5f, S - 6, RPlate, RShadow, 2);
            if (D >= 2) k.rect(x, y + 12.5f, S - 4, 2, RAccent, RAccent, 3);
            break;
        case Pattern::Brick:
            break;
        }
    }

    if (cfg.ext3d && D >= 1) {
        if (!nU) k.rect(x, y + S / 2 - T - B / 2, S - 2 * T, B, RLight, RLight, 5);
        if (!nL) k.rect(x - S / 2 + T + B / 2, y, B, S - 2 * T, RLight, RLight, 5);
        if (!nD) k.rect(x, y - S / 2 + T + B * 0.7f, S - 2 * T, B * 1.4f, RShadow, RShadow, 5);
        if (!nR) k.rect(x + S / 2 - T - B * 0.7f, y, B * 1.4f, S - 2 * T, RShadow, RShadow, 5);
    }

    if (!nU) k.rect(x, y + S / 2 - T / 2, S, T, RAccent, RAccent, 6);
    if (!nD) k.rect(x, y - S / 2 + T / 2, S, T, RAccent, RAccent, 6);
    if (!nL) k.rect(x - S / 2 + T / 2, y, T, S, RAccent, RAccent, 6);
    if (!nR) k.rect(x + S / 2 - T / 2, y, T, S, RAccent, RAccent, 6);

    if (D >= 2) {
        if (!nU && !nL) k.rect(x - S / 2 + 3, y + S / 2 - 3, 5, 5, RLight, RAccent, 7);
        if (!nU && !nR) k.rect(x + S / 2 - 3, y + S / 2 - 3, 5, 5, RLight, RAccent, 7);
        if (!nD && !nL) k.rect(x - S / 2 + 3, y - S / 2 + 3, 5, 5, RLight, RAccent, 7);
        if (!nD && !nR) k.rect(x + S / 2 - 3, y - S / 2 + 3, 5, 5, RLight, RAccent, 7);
    }

    // Style-specific construction: styles differ by geometry, not only palette.
    int style = std::clamp(cfg.style, 0, static_cast<int>(kStyles.size()) - 1);
    int phase = (c.gx * 31 + c.gy * 17 + style * 7) & 3;
    if (D >= 1) {
        switch (style) {
        case 0: // Modern
            k.rect(x, y, 20, 2, RLight, RLight, 8);
            if (phase & 1) k.rect(x - 8, y, 2, 12, RPlate, RPlate, 8);
            break;
        case 1: // Tech
            k.rect(x, y + 8, 20, 2, RAccent, RAccent, 8);
            k.rect(x, y - 8, 20, 2, RAccent, RAccent, 8);
            if (phase == 0 || phase == 2) k.rect(x + 9, y, 5, 5, RLight, RAccent, 9);
            break;
        case 2: // Hell
            k.rect(x - 6, y + 6, 12, 2, RAccent, RAccent, 8);
            if (phase != 1) k.rect(x + 5, y - 5, 8, 2, RGlow, RGlow, 8);
            if (D >= 2 && phase == 3) k.rect(x - 10, y - 9, 2, 8, RLight, RAccent, 9);
            break;
        case 3: // Cyber
            k.rect(x - 6, y + 7, 10, 2, RAccent, RAccent, 8);
            k.rect(x + 1, y + 1, 2, 10, RAccent, RAccent, 8);
            k.rect(x + 6, y - 5, 8, 2, RGlow, RGlow, 9);
            break;
        case 4: // Void
            k.rect(x, y, 11, 11, RShadow, RShadow, 8);
            if (phase == 0) k.rect(x + 9, y + 9, 3, 3, RAccent, RLight, 9);
            break;
        case 5: // Abyssal
            k.rect(x - 5, y + 7, 18, 2, RLight, RLight, 8);
            k.rect(x + 4, y - 7, 15, 2, RAccent, RAccent, 8);
            if (phase & 1) k.rect(x - 9, y - 2, 2, 8, RGlow, RGlow, 9);
            break;
        case 6: // Glow
            k.rect(x, y, 18, 2, RLight, RLight, 8);
            k.rect(x, y, 2, 18, RLight, RLight, 8);
            break;
        case 7: // Circuit
            k.rect(x - 7, y + 5, 13, 2, RAccent, RAccent, 8);
            k.rect(x - 7, y - 2, 2, 9, RAccent, RAccent, 8);
            k.rect(x - 7, y + 5, 4, 4, RLight, RAccent, 9);
            break;
        case 8: // Moonlit
            k.rect(x - 6, y + 5, 9, 9, RLight, RPlate, 8);
            k.rect(x + 6, y - 5, 9, 9, RShadow, RLight, 8);
            break;
        case 9: // Skyline
            k.rect(x - 8, y, 3, 22, RPlate, RShadow, 8);
            k.rect(x + 4, y + 5, 6, 5, RAccent, RAccent, 9);
            if (phase == 0 || phase == 3) k.rect(x + 4, y - 5, 6, 5, RLight, RAccent, 9);
            break;
        case 10: // Fortress
            k.rect(x, y, 2, 22, RShadow, RShadow, 8);
            if (phase & 1) k.rect(x - 8, y + 9, 6, 4, RLight, RShadow, 9);
            else k.rect(x + 8, y + 9, 6, 4, RLight, RShadow, 9);
            break;
        case 11: // Frost
            k.rect(x - 5, y + 5, 3, 13, RLight, RLight, 8);
            k.rect(x + 4, y - 4, 3, 11, RGlow, RLight, 8);
            k.rect(x - 8, y - 8, 8, 2, RLight, RLight, 9);
            break;
        case 12: // Voltage
            k.rect(x - 8, y, 4, 16, RPlate, RAccent, 8);
            k.rect(x + 8, y, 4, 16, RPlate, RAccent, 8);
            k.rect(x, y + 8, 10, 2, RAccent, RAccent, 9);
            break;
        case 13: // Candy
            k.rect(x, y, 14, 14, RPlate, RAccent, 8);
            k.rect(x - 8, y + 7, 3, 3, RLight, RLight, 9);
            k.rect(x + 8, y - 7, 3, 3, RLight, RLight, 9);
            break;
        case 14: // Neon
            k.rect(x - 7, y + 9, 12, 2, RGlow, RGlow, 8);
            k.rect(x + 7, y - 9, 12, 2, RGlow, RGlow, 8);
            k.rect(x - 9, y - 3, 2, 10, RAccent, RAccent, 9);
            break;
        case 15: // Nightmare
            k.rect(x - 7, y, 2, 20, RAccent, RAccent, 8);
            k.rect(x, y, 2, 20, RAccent, RAccent, 8);
            k.rect(x + 7, y, 2, 20, RAccent, RAccent, 8);
            if (phase == 1) k.rect(x + 6, y + 7, 5, 5, RLight, RGlow, 9);
            break;
        case 16: // Reactor
            k.rect(x, y, 18, 3, RAccent, RAccent, 8);
            k.rect(x, y, 3, 18, RAccent, RAccent, 8);
            k.rect(x, y, 7, 7, RGlow, RLight, 9);
            break;
        case 17: // Gilded
            k.rect(x, y + 9, 20, 3, RAccent, RAccent, 8);
            k.rect(x - 9, y, 3, 20, RAccent, RAccent, 8);
            if (phase & 1) k.rect(x + 8, y - 8, 4, 4, RLight, RAccent, 9);
            break;
        case 18: // Stone
            k.rect(x - 6, y + 4, 12, 2, RShadow, RShadow, 8);
            k.rect(x + 4, y - 7, 8, 2, RShadow, RShadow, 8);
            if (phase == 2) k.rect(x - 9, y - 2, 5, 3, RLight, RShadow, 9);
            break;
        case 19: // Solar
            k.rect(x, y, 20, 2, RAccent, RAccent, 8);
            k.rect(x, y, 2, 20, RAccent, RAccent, 8);
            if (phase == 0) k.rect(x + 7, y + 7, 5, 2, RLight, RLight, 9);
            break;
        case 20: // Inferno
            k.rect(x - 8, y + 4, 16, 2, RAccent, RAccent, 8);
            k.rect(x + 4, y - 6, 2, 10, RGlow, RGlow, 8);
            if (phase == 3) k.rect(x - 8, y - 9, 7, 2, RLight, RAccent, 9);
            break;
        case 21: // Thorn
            k.rect(x - 7, y + 6, 15, 2, RAccent, RAccent, 8);
            k.rect(x - 7, y + 1, 2, 11, RAccent, RAccent, 8);
            k.rect(x + 6, y - 6, 5, 5, RGlow, RAccent, 9);
            break;
        default:
            break;
        }
    }
}

void brickPrims(std::vector<Cell> const& cells, Config const& cfg, std::vector<Prim>& out) {
    std::map<int, std::vector<size_t>> rows;
    for (size_t i = 0; i < cells.size(); ++i) rows[cells[i].gy].push_back(i);
    float rowH = cfg.detail == 0 ? 28.5f : 13.5f;

    for (auto& [gy, v] : rows) {
        std::sort(v.begin(), v.end(), [&](size_t a, size_t b) { return cells[a].gx < cells[b].gx; });
        size_t a = 0;
        while (a < v.size()) {
            size_t b = a;
            while (b + 1 < v.size() && cells[v[b + 1]].gx == cells[v[b]].gx + 1) ++b;

            if (cfg.detail == 0) {
                for (size_t i = a; i <= b; ++i) {
                    Sink k{out, &cells[v[i]]};
                    k.rect(cells[v[i]].x, cells[v[i]].y, S - 1.5f, rowH, RPlate, RShadow, 2);
                }
                a = b + 1;
                continue;
            }

            bool topAligned = ((gy & 1) == 0);
            for (size_t i = a; i <= b; ++i) {
                Cell const& c = cells[v[i]];
                Sink k{out, &c};
                float yy = c.y + (topAligned ? 7.5f : -7.5f);
                k.rect(c.x, yy, S - 1.5f, rowH, RPlate, RShadow, 2);
            }
            {
                Cell const& first = cells[v[a]];
                Cell const& last = cells[v[b]];
                float yOff = topAligned ? -7.5f : 7.5f;
                Sink k{out, &first};
                k.rect(first.x - 7.5f, first.y + yOff, 13.5f, rowH, RPlate, RShadow, 2);
                for (size_t i = a; i < b; ++i) {
                    Cell const& l = cells[v[i]];
                    Cell const& r = cells[v[i + 1]];
                    Sink k2{out, &l};
                    k2.rect((l.x + r.x) / 2, l.y + yOff, S - 1.5f, rowH, RPlate, RShadow, 2);
                }
                Sink k3{out, &last};
                k3.rect(last.x + 7.5f, last.y + yOff, 13.5f, rowH, RPlate, RShadow, 2);
            }
            a = b + 1;
        }
    }
}

} // namespace

std::vector<Prim> blockPrims(std::vector<Cell> const& cells, Config const& cfg) {
    std::vector<Prim> out;
    if (cells.empty()) return out;
    Pattern pat = resolvePattern(cfg);

    std::set<std::pair<int, int>> occ;
    for (auto const& c : cells) occ.insert({c.gx, c.gy});
    auto has = [&](int gx, int gy) { return occ.count({gx, gy}) > 0; };

    for (auto const& c : cells) {
        cellPrims(c, has(c.gx, c.gy + 1), has(c.gx, c.gy - 1), has(c.gx - 1, c.gy), has(c.gx + 1, c.gy), cfg, pat, out);
    }
    if (pat == Pattern::Brick) brickPrims(cells, cfg, out);
    return out;
}

// ---------------------------------------------------------------------------
//  Copies of slopes / spikes / saws / orbs
// ---------------------------------------------------------------------------

std::vector<Prim> copyPrims(std::vector<Src> const& srcs, Config const& cfg) {
    std::vector<Prim> out;
    auto push = [&](size_t i, float scale, int fill, int line, int z) {
        Prim p;
        p.copy = true;
        p.src = static_cast<int>(i);
        p.scale = scale;
        p.fill = fill;
        p.line = line;
        p.z = z;
        p.x = srcs[i].x;
        p.y = srcs[i].y;
        p.zl = srcs[i].zl;
        p.zo = srcs[i].zo;
        out.push_back(p);
    };
    int D = cfg.detail;
    for (size_t i = 0; i < srcs.size(); ++i) {
        switch (srcs[i].cat) {
        case CatShape:
            if (!cfg.catSlopes) break;
            if (D >= 2) push(i, 1.25f, RGlow, RGlow, -1);
            if (cfg.hideSlopes) push(i, 1.f, RFill, RAccent, 3);
            if (D >= 1) push(i, 0.7f, RPlate, RShadow, 4);
            break;
        case CatSpike:
            if (!cfg.catSpikes) break;
            if (D >= 2) push(i, 1.3f, RGlow, RGlow, -1);
            if (cfg.hideHazards) push(i, 1.f, RFill, RAccent, 3);
            break;
        case CatSaw:
            if (!cfg.catSaws) break;
            if (D >= 2) push(i, 1.2f, RGlow, RGlow, -1);
            if (cfg.hideHazards) push(i, 1.f, RFill, RAccent, 3);
            if (D >= 1) push(i, 0.55f, RPlate, RLight, 4);
            break;
        case CatOrb:
            if (!cfg.catOrbs) break;
            if (D >= 1) push(i, 1.4f, RGlow, RGlow, -1);
            break;
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
//  Strings
// ---------------------------------------------------------------------------

std::string primToString(Prim const& p, std::vector<Src> const& srcs, Config const& cfg, int base) {
    std::map<int, std::string> kv;
    if (!p.copy) {
        kv[1] = "1";
        kv[2] = num(p.x);
        kv[3] = num(p.y);
        kv[128] = num(p.w / S);
        kv[129] = num(p.h / S);
    } else {
        auto const& orig = srcs[static_cast<size_t>(p.src)].kv;
        kv = orig;
        for (int k : {32, 33, 41, 42, 43, 44, 57, 108, 51, 71}) kv.erase(k);
        double sx = 1, sy = 1;
        auto it128 = orig.find(128), it129 = orig.find(129), it32 = orig.find(32);
        if (it128 != orig.end() || it129 != orig.end()) {
            if (it128 != orig.end()) sx = std::atof(it128->second.c_str());
            if (it129 != orig.end()) sy = std::atof(it129->second.c_str());
        } else if (it32 != orig.end()) {
            sx = sy = std::atof(it32->second.c_str());
        }
        kv[128] = num(sx * p.scale);
        kv[129] = num(sy * p.scale);
    }
    kv[21] = std::to_string(base + p.fill);
    kv[22] = std::to_string(base + p.line);
    if (p.zl != 0) kv[24] = std::to_string(p.zl);
    kv[25] = std::to_string(p.zo + p.z);
    kv[20] = std::to_string(cfg.layer);
    kv[61] = std::to_string(kDecoTag);
    kv[121] = "1";

    std::string s;
    for (auto const& [k, v] : kv) {
        s += std::to_string(k);
        s += ',';
        s += v;
        s += ',';
    }
    if (!s.empty()) s.back() = ';';
    return s;
}

static std::string rectStr(float cx, float cy, float w, float h, int channel, int zLayer, int zOrder, int layer, int tag) {
    std::string s = "1,1,2," + num(cx) + ",3," + num(cy) + ",128," + num(w / S) + ",129," + num(h / S);
    s += ",21," + std::to_string(channel) + ",22," + std::to_string(channel);
    s += ",24," + std::to_string(zLayer) + ",25," + std::to_string(zOrder);
    s += ",20," + std::to_string(layer) + ",61," + std::to_string(tag) + ",121,1;";
    return s;
}

std::vector<std::string> backgroundStrings(Area a, Config const& cfg, int base, int maxCount) {
    std::vector<std::string> out;
    if (!cfg.bgOn || cfg.bgMode == 3 || maxCount <= 0) return out;

    float margin = 90.f;
    float tile = 60.f;
    float x0 = std::floor((a.x0 - margin) / tile) * tile;
    float y0 = std::max(0.f, std::floor((a.y0 - margin) / tile) * tile);
    float x1 = a.x1 + margin;
    float y1 = a.y1 + margin;
    while (((x1 - x0) / tile + 1) * ((y1 - y0) / tile + 1) > maxCount) tile += 30.f;

    int zLayer = -3;
    for (float y = y0; y < y1; y += tile) {
        for (float x = x0; x < x1; x += tile) {
            int ix = static_cast<int>(std::lround(x / tile));
            int iy = static_cast<int>(std::lround(y / tile));
            int role = ((ix + iy) & 1) ? RBgA : RBgB;
            out.push_back(rectStr(x + tile / 2, y + tile / 2, tile, tile, base + role, zLayer, -5, cfg.layer, kBgTag));
        }
    }
    return out;
}

std::vector<std::string> triggerStrings(Config const& cfg, int base) {
    std::vector<std::string> out;
    Palette pal = makePalette(cfg);
    RGB bgA = pal.c[RBgA], bgB = pal.c[RBgB], ground = pal.ground, line = pal.c[RAccent];
    if (cfg.bgMode == 1) {
        bgA = {10, 10, 12}; bgB = {18, 18, 22}; ground = {20, 20, 24}; line = {70, 70, 80};
    } else if (cfg.bgMode == 2) {
        bgA = {190, 195, 205}; bgB = {160, 165, 178}; ground = {140, 145, 158}; line = {255, 255, 255};
    }
    pal.c[RBgA] = bgA;
    pal.c[RBgB] = bgB;

    int k = 0;
    auto trig = [&](RGB c, int channel, double opacity) {
        float x = -45.f - 30.f * (k / 6);
        float y = 15.f + 30.f * (k % 6);
        ++k;
        std::string s = "1,899,2," + num(x) + ",3," + num(y);
        s += ",7," + std::to_string(c.r) + ",8," + std::to_string(c.g) + ",9," + std::to_string(c.b);
        s += ",10,0,35," + num(opacity) + ",23," + std::to_string(channel);
        s += ",20," + std::to_string(cfg.layer) + ",61," + std::to_string(kTrigTag) + ";";
        out.push_back(s);
    };
    for (int r = 0; r < RCount; ++r) {
        double op = 1.0;
        if (r == RGlow) op = 0.4;
        if (r == RBgA || r == RBgB) op = 0.6;
        trig(pal.c[r], base + r, op);
    }
    if (cfg.bgOn && cfg.bgMode != 3) {
        trig(bgA, 1000, 1.0);
        trig(ground, 1001, 1.0);
        trig(ground, 1009, 1.0);
        trig(line, 1002, 1.0);
    }
    return out;
}

} // namespace deco
