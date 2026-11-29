#include "Editor.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>

using namespace geode::prelude;

namespace deco {

static Config g_cfg;
static bool g_loaded = false;
static int g_version = 0;

static void loadCfg() {
    auto* m = Mod::get();
    Config c;
    c.style      = m->getSavedValue<int>("style", c.style);
    c.pattern    = m->getSavedValue<int>("pattern", c.pattern);
    c.ext3d      = m->getSavedValue<bool>("ext3d", c.ext3d);
    c.detail     = m->getSavedValue<int>("detail", c.detail);
    c.layer      = m->getSavedValue<int>("layer", c.layer);
    c.bgOn       = m->getSavedValue<bool>("bgOn", c.bgOn);
    c.bgMode     = m->getSavedValue<int>("bgMode", c.bgMode);
    c.catBlocks  = m->getSavedValue<bool>("catBlocks", c.catBlocks);
    c.catSlopes  = m->getSavedValue<bool>("catSlopes", c.catSlopes);
    c.catSpikes  = m->getSavedValue<bool>("catSpikes", c.catSpikes);
    c.catSaws    = m->getSavedValue<bool>("catSaws", c.catSaws);
    c.catOrbs    = m->getSavedValue<bool>("catOrbs", c.catOrbs);
    c.hideBlocks = m->getSavedValue<bool>("hideBlocks", c.hideBlocks);
    c.hideSlopes = m->getSavedValue<bool>("hideSlopes", c.hideSlopes);
    c.hideHazards= m->getSavedValue<bool>("hideHazards", c.hideHazards);
    c.custom     = m->getSavedValue<int>("custom", c.custom);
    c.style   = std::clamp(c.style, 0, static_cast<int>(allStyles().size()) - 1);
    c.pattern = std::clamp(c.pattern, 0, kPatternCount);
    c.detail  = std::clamp(c.detail, 0, 2);
    c.layer   = std::clamp(c.layer, 1, 99);
    c.bgMode  = std::clamp(c.bgMode, 0, 3);
    c.custom  = std::clamp(c.custom, -1, kCustomCount - 1);
    g_cfg = c;
}

Config& cfg() {
    if (!g_loaded) {
        loadCfg();
        g_loaded = true;
    }
    return g_cfg;
}

void saveCfg() {
    auto* m = Mod::get();
    Config const& c = cfg();
    m->setSavedValue<int>("style", c.style);
    m->setSavedValue<int>("pattern", c.pattern);
    m->setSavedValue<bool>("ext3d", c.ext3d);
    m->setSavedValue<int>("detail", c.detail);
    m->setSavedValue<int>("layer", c.layer);
    m->setSavedValue<bool>("bgOn", c.bgOn);
    m->setSavedValue<int>("bgMode", c.bgMode);
    m->setSavedValue<bool>("catBlocks", c.catBlocks);
    m->setSavedValue<bool>("catSlopes", c.catSlopes);
    m->setSavedValue<bool>("catSpikes", c.catSpikes);
    m->setSavedValue<bool>("catSaws", c.catSaws);
    m->setSavedValue<bool>("catOrbs", c.catOrbs);
    m->setSavedValue<bool>("hideBlocks", c.hideBlocks);
    m->setSavedValue<bool>("hideSlopes", c.hideSlopes);
    m->setSavedValue<bool>("hideHazards", c.hideHazards);
    m->setSavedValue<int>("custom", c.custom);
    ++g_version;
}

int cfgVersion() { return g_version; }

namespace GT {
constexpr int Solid = 0;
constexpr int Hazard = 2;
constexpr int Slope = 25;
}

static bool isSawId(int id) {
    static std::set<int> const ids = {88, 89, 98, 183, 184, 185, 186, 187, 188, 397, 398, 399,
                                      675, 676, 677, 678, 679, 680, 740, 741, 742, 743, 744, 745, 746, 747};
    return ids.count(id) > 0;
}

static bool isOrbOrPad(int id, int type) {
    static std::set<int> const ids = {35, 36, 67, 84, 140, 141, 1022, 1330, 1332, 1333, 1594, 1704, 1751};
    static std::set<int> const types = {8, 9, 10, 11, 12, 13, 29, 32, 34, 35, 36, 37, 38};
    return ids.count(id) > 0 || types.count(type) > 0;
}

static bool isOurs(GameObject* o) {
    int t = o->m_editorLayer2;
    return t == kDecoTag || t == kBgTag || t == kTrigTag;
}

Result decorate(LevelEditorLayer* lel, EditorUI* ui) {
    if (!lel || !ui) return {false, "Editor is not ready"};
    Config c = cfg();

    CCArray* sel = ui->getSelectedObjects();
    if (!sel || sel->count() == 0) return {false, "Select some objects first"};

    int base = static_cast<int>(Mod::get()->getSettingValue<int64_t>("base-channel"));
    int maxObjects = static_cast<int>(Mod::get()->getSettingValue<int64_t>("max-objects"));
    base = std::clamp(base, 1, 980);
    maxObjects = std::max(500, maxObjects);

    std::map<std::pair<int, int>, Cell> cellMap;
    std::vector<Src> srcs;
    Area area{1e9f, 1e9f, -1e9f, -1e9f};
    int skipped = 0;

    for (auto obj : CCArrayExt<GameObject*>(sel)) {
        if (!obj || isOurs(obj)) continue;
        int id = obj->m_objectID;
        int type = static_cast<int>(obj->m_objectType);

        // Use the exact X/Y stored in the object's level data.
        // getPosition() can be affected by the editor node transform, while
        // object strings use the coordinates that createObjectsFromString()
        // expects. Keeping both sides on the same coordinate source prevents
        // generated deco from being vertically displaced from the original.
        auto objectKV = parseObjectString(obj->getSaveString(lel));
        auto itX = objectKV.find(2);
        auto itY = objectKV.find(3);
        if (itX == objectKV.end() || itY == objectKV.end()) continue;

        float x = static_cast<float>(std::atof(itX->second.c_str()));
        float y = static_cast<float>(std::atof(itY->second.c_str()));

        int cat = -1;
        bool isBlock = false;
        bool wanted = false;

        if (type == GT::Hazard) {
            cat = isSawId(id) ? CatSaw : CatSpike;
            wanted = cat == CatSaw ? c.catSaws : c.catSpikes;
        } else if (isOrbOrPad(id, type)) {
            cat = CatOrb;
            wanted = c.catOrbs;
        } else if (type == GT::Solid || type == GT::Slope) {
            CCRect r = obj->getObjectRect();
            bool full = std::fabs(r.size.width - 30.f) < 3.f && std::fabs(r.size.height - 30.f) < 3.f;
            if (type == GT::Solid && full) {
                isBlock = true;
                wanted = c.catBlocks;
            } else {
                cat = CatShape;
                wanted = c.catSlopes;
            }
        } else {
            continue;
        }
        if (!wanted) { ++skipped; continue; }

        area.x0 = std::min(area.x0, x);
        area.y0 = std::min(area.y0, y);
        area.x1 = std::max(area.x1, x);
        area.y1 = std::max(area.y1, y);

        int zl = static_cast<int>(obj->getObjectZLayer());
        int zo = obj->getObjectZOrder();

        if (isBlock) {
            Cell cell;
            cell.gx = static_cast<int>(std::floor(x / 30.f));
            cell.gy = static_cast<int>(std::floor(y / 30.f));
            cell.x = x;
            cell.y = y;
            cell.zl = zl;
            cell.zo = zo;
            cellMap.emplace(std::make_pair(cell.gx, cell.gy), cell);
        } else {
            Src s;
            s.kv = std::move(objectKV);
            if (s.kv.empty() || !s.kv.count(1)) continue;
            s.x = x;
            s.y = y;
            s.zl = zl;
            s.zo = zo;
            s.cat = cat;
            srcs.push_back(std::move(s));
        }
    }

    if (cellMap.empty() && srcs.empty()) {
        return {false, skipped > 0 ? "Nothing to decorate - check categories in Settings"
                                   : "Nothing decoratable in the selection"};
    }

    std::vector<Cell> cells;
    cells.reserve(cellMap.size());
    for (auto& [k, v] : cellMap) cells.push_back(v);

    std::vector<Prim> prims = blockPrims(cells, c);
    std::vector<Prim> copies = copyPrims(srcs, c);
    prims.insert(prims.end(), copies.begin(), copies.end());

    bool truncated = false;
    int budget = maxObjects - 16;
    if (static_cast<int>(prims.size()) > budget) {
        prims.resize(static_cast<size_t>(std::max(0, budget)));
        truncated = true;
    }
    int bgBudget = std::max(0, std::min(600, maxObjects - static_cast<int>(prims.size()) - 16));
    std::vector<std::string> bg = backgroundStrings(area, c, base, bgBudget);
    std::vector<std::string> trig = triggerStrings(c, base);

    {
        std::vector<GameObject*> remove;
        auto inside = [](Area const& a, float m, CCPoint p) {
            return p.x >= a.x0 - m && p.x <= a.x1 + m && p.y >= a.y0 - m && p.y <= a.y1 + m;
        };
        if (CCArray* all = lel->getAllObjects()) {
            for (auto o : CCArrayExt<GameObject*>(all)) {
                if (!o || o->m_isSelected) continue;
                int tag = o->m_editorLayer2;
                if (tag == kTrigTag) remove.push_back(o);
                else if (tag == kDecoTag && inside(area, 40.f, o->getPosition())) remove.push_back(o);
                else if (tag == kBgTag && inside(area, 160.f, o->getPosition())) remove.push_back(o);
            }
        }
        for (auto o : remove) lel->removeObject(o, true);
    }

    std::string buf;
    int inBuf = 0;
    int created = 0;
    auto flush = [&]() {
        if (buf.empty()) return;
        lel->createObjectsFromString(buf, true, true);
        buf.clear();
        inBuf = 0;
    };
    auto push = [&](std::string const& s) {
        buf += s;
        ++created;
        if (++inBuf >= 1500) flush();
    };

    for (auto const& s : trig) push(s);
    for (auto const& s : bg) push(s);
    for (auto const& p : prims) push(primToString(p, srcs, c, base));
    flush();

    std::string msg = "Decorated " + std::to_string(cells.size() + srcs.size()) + " objects (" +
                      std::to_string(created) + " deco pieces)";
    if (truncated) msg += " - object limit reached, raise it in mod settings";
    return {true, msg};
}

Result clearDeco(LevelEditorLayer* lel, EditorUI* ui) {
    if (!lel) return {false, "Editor is not ready"};
    if (ui) ui->deselectAll();
    std::vector<GameObject*> remove;
    if (CCArray* all = lel->getAllObjects()) {
        for (auto o : CCArrayExt<GameObject*>(all)) {
            if (o && isOurs(o)) remove.push_back(o);
        }
    }
    for (auto o : remove) lel->removeObject(o, true);
    return {true, "Removed " + std::to_string(remove.size()) + " deco objects"};
}

} // namespace deco
