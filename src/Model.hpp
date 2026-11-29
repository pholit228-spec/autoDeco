// Pure data / geometry layer (no Geode dependency): generates decoration
// primitives and converts them to Geometry Dash object strings.
#pragma once
#include <array>
#include <map>
#include <string>
#include <vector>

namespace deco {

// editor-layer-2 tags used to recognise objects made by this mod
constexpr int kDecoTag = 99;   // decoration pieces
constexpr int kBgTag   = 98;   // background tiles
constexpr int kTrigTag = 97;   // colour triggers

struct RGB { unsigned char r, g, b; };

enum class Pattern : int { Plate = 0, Brick, Circuit, Stripes, Checker, Dots, Bars };
constexpr int kPatternCount = 7;
char const* patternName(int index);

// colour roles -> colour channels (base + role)
enum Role : int { RFill = 0, RPlate, RAccent, RGlow, RShadow, RLight, RBgA, RBgB, RCount };

struct StyleDef {
    char const* name;
    char const* desc;
    Pattern pattern;
    RGB fill, plate, accent, glow, shadow, light, bg, ground;
};

std::vector<StyleDef> const& allStyles();
constexpr int kCustomCount = 12;
RGB customColor(int i);
char const* customColorName(int i);

struct Config {
    int  style = 1;          // index into allStyles()
    int  pattern = 0;        // 0 = auto, 1.. = Pattern + 1
    bool ext3d = true;
    int  detail = 2;         // 0 low, 1 medium, 2 full
    int  layer = 10;         // editor layer for the decoration
    bool bgOn = true;
    int  bgMode = 0;         // 0 style-matched, 1 dark, 2 light, 3 none
    bool catBlocks = true, catSlopes = true, catSpikes = true, catSaws = false, catOrbs = false;
    bool hideBlocks = true, hideSlopes = true, hideHazards = true;
    int  custom = -1;        // -1 = style default colour
};

struct Palette {
    std::array<RGB, RCount> c;
    RGB ground;
};
Palette makePalette(Config const& cfg);
Pattern resolvePattern(Config const& cfg);

// one full 30x30 block of the selection
struct Cell {
    int gx = 0, gy = 0;
    float x = 0, y = 0;      // real position of the source block
    int zl = 0, zo = 0;      // z layer / z order of the source block
};

// a source object that gets copied (slopes, spikes, saws, orbs...)
enum SrcCat : int { CatShape = 0, CatSpike, CatSaw, CatOrb };
struct Src {
    std::map<int, std::string> kv;   // parsed object string
    float x = 0, y = 0;
    int zl = 0, zo = 0;
    int cat = CatShape;
};

struct Prim {
    bool copy = false;       // false: scaled block rect, true: copy of a source object
    float x = 0, y = 0, w = 0, h = 0;
    int fill = RFill, line = RFill;
    int z = 0;               // z order offset relative to the source
    float scale = 1.f;       // copies only
    int src = -1;            // copies only
    int zl = 0, zo = 0;
};

std::map<int, std::string> parseObjectString(std::string const& s);
std::string num(double v);

std::vector<Prim> blockPrims(std::vector<Cell> const& cells, Config const& cfg);
std::vector<Prim> copyPrims(std::vector<Src> const& srcs, Config const& cfg);
std::string primToString(Prim const& p, std::vector<Src> const& srcs, Config const& cfg, int baseChannel);

struct Area { float x0, y0, x1, y1; };
std::vector<std::string> backgroundStrings(Area area, Config const& cfg, int baseChannel, int maxCount);
std::vector<std::string> triggerStrings(Config const& cfg, int baseChannel);

} // namespace deco
