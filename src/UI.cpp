#include "Editor.hpp"

#include <algorithm>
#include <string>
#include <vector>

using namespace geode::prelude;
using namespace deco;

namespace {

constexpr char const* kGreen = "GJ_button_01.png";
constexpr char const* kGrey = "GJ_button_04.png";
constexpr char const* kRed = "GJ_button_06.png";

ButtonSprite* mk(std::string const& text, int width, char const* tex, float scale = 0.55f, float height = 26.f) {
    auto spr = ButtonSprite::create(text.c_str(), width, true, "goldFont.fnt", tex, height, scale);
    if (!spr) spr = ButtonSprite::create(text.c_str());
    return spr;
}

char const* detailName(int d) {
    static char const* n[3] = {"Low", "Medium", "Full"};
    return n[std::clamp(d, 0, 2)];
}

char const* bgModeName(int m) {
    static char const* n[4] = {"Style-Matched", "Dark", "Light", "None"};
    return n[std::clamp(m, 0, 3)];
}

std::string onOff(bool v) { return v ? "ON" : "OFF"; }

ccColor4F c4(RGB c, float a = 1.f) { return ccColor4F{c.r / 255.f, c.g / 255.f, c.b / 255.f, a}; }

void drawRect(CCDrawNode* d, float x, float y, float w, float h, ccColor4F fill, ccColor4F line) {
    CCPoint v[4] = {ccp(x - w / 2, y - h / 2), ccp(x + w / 2, y - h / 2), ccp(x + w / 2, y + h / 2), ccp(x - w / 2, y + h / 2)};
    d->drawPolygon(v, 4, fill, 0.4f, line);
}

void drawTri(CCDrawNode* d, float x, float y, float s, ccColor4F fill, ccColor4F line, float border) {
    CCPoint v[3] = {ccp(x - s, y - s), ccp(x + s, y - s), ccp(x, y + s)};
    d->drawPolygon(v, 3, fill, border, line);
}

// small U-shaped fortress (floor, two towers, spikes) drawn with the real generator
void drawPreview(CCDrawNode* d, Config const& c) {
    Palette pal = makePalette(c);
    std::vector<Cell> cells;
    auto add = [&](int gx, int gy) {
        Cell k;
        k.gx = gx;
        k.gy = gy;
        k.x = 25.f + 30.f * gx;
        k.y = 27.f + 30.f * gy;
        cells.push_back(k);
    };
    for (int gx = 0; gx <= 10; ++gx) add(gx, 0);
    add(0, 1);
    add(10, 1);

    auto prims = blockPrims(cells, c);
    std::stable_sort(prims.begin(), prims.end(), [](Prim const& a, Prim const& b) { return a.z < b.z; });
    for (auto const& p : prims) {
        float a = p.fill == RGlow ? 0.4f : 1.f;
        drawRect(d, p.x, p.y, p.w, p.h, c4(pal.c[p.fill], a), c4(pal.c[p.line], a));
    }
    if (c.catSpikes) {
        for (int gx = 1; gx <= 9; ++gx) {
            float x = 25.f + 30.f * gx, y = 57.f;
            if (c.detail >= 2) drawTri(d, x, y + 3, 19.f, c4(pal.c[RGlow], 0.3f), c4(pal.c[RGlow], 0.3f), 0.f);
            if (c.hideHazards) drawTri(d, x, y, 14.f, c4(pal.c[RFill]), c4(pal.c[RAccent]), 0.8f);
            else drawTri(d, x, y, 14.f, c4({20, 20, 28}), c4({255, 255, 255}), 0.8f);
        }
    }
}

// ---------------------------------------------------------------------------
//  All styles popup
// ---------------------------------------------------------------------------

class AllStylesPopup : public Popup {
protected:
    bool init() {
        if (!Popup::init(420.f, 235.f)) return false;
        this->setTitle("All Deco Styles");
        int rowSizes[4] = {7, 6, 6, 3};
        float ys[4] = {58.f, 28.f, -2.f, -32.f};
        auto const& styles = allStyles();
        int idx = 0;
        for (int r = 0; r < 4; ++r) {
            int n = rowSizes[r];
            int w = r == 0 ? 54 : 62;
            float step = r == 0 ? 58.f : 66.f;
            for (int i = 0; i < n && idx < static_cast<int>(styles.size()); ++i, ++idx) {
                bool sel = idx == cfg().style;
                auto spr = mk(styles[idx].name, w, sel ? kGreen : kGrey, 0.42f, 24.f);
                auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AllStylesPopup::onPick));
                btn->setTag(idx);
                float x = (i - (n - 1) / 2.f) * step;
                m_buttonMenu->addChildAtPosition(btn, Anchor::Center, ccp(x, ys[r]));
            }
        }
        return true;
    }

    void onPick(CCObject* sender) {
        cfg().style = static_cast<CCNode*>(sender)->getTag();
        saveCfg();
        this->keyBackClicked();
    }

public:
    static AllStylesPopup* create() {
        auto ret = new AllStylesPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ---------------------------------------------------------------------------
//  Settings popup
// ---------------------------------------------------------------------------

class SettingsPopup : public Popup {
protected:
    std::vector<CCNode*> m_dyn;

    bool init() {
        if (!Popup::init(350.f, 235.f)) return false;
        this->setTitle("Studio Settings");
        this->rebuild();
        return true;
    }

    void clearDyn() {
        for (auto n : m_dyn) n->removeFromParent();
        m_dyn.clear();
    }

    void addBtn(std::string const& text, int w, char const* tex, int tag, float x, float y, float scale = 0.5f) {
        auto btn = CCMenuItemSpriteExtra::create(mk(text, w, tex, scale, 24.f), this, menu_selector(SettingsPopup::onTap));
        btn->setTag(tag);
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, ccp(x, y));
        m_dyn.push_back(btn);
    }

    void rebuild() {
        clearDyn();
        Config const& c = cfg();

        addBtn("3D Extrusion: " + onOff(c.ext3d), 150, c.ext3d ? kGreen : kGrey, 1, -82, 66);
        addBtn(std::string("Detail: ") + detailName(c.detail), 150, kGrey, 2, 82, 66);
        addBtn(std::string("Pattern: ") + (c.pattern == 0 ? "Auto" : patternName(c.pattern - 1)), 150, c.pattern == 0 ? kGreen : kGrey, 3, -82, 38);
        addBtn("Layer: " + std::to_string(c.layer), 150, kGrey, 4, 82, 38);
        addBtn(std::string("BG: ") + bgModeName(c.bgMode), 210, kGreen, 5, 0, 10);

        char const* names[5] = {"Blocks", "Slopes", "Spikes", "Saws", "Orbs"};
        bool vals[5] = {c.catBlocks, c.catSlopes, c.catSpikes, c.catSaws, c.catOrbs};
        for (int i = 0; i < 5; ++i) addBtn(names[i], 60, vals[i] ? kGreen : kRed, 10 + i, (i - 2) * 64.f, -18, 0.45f);

        addBtn("Custom Colour", 130, kGreen, 20, -78, -46);
        addBtn("Reset", 60, kRed, 21, 88, -46, 0.45f);

        auto swatch = CCDrawNode::create();
        Palette pal = makePalette(c);
        RGB col = c.custom >= 0 ? customColor(c.custom) : pal.c[RAccent];
        drawRect(swatch, 0, 0, 22, 22, c4(col), c4({255, 255, 255}));
        m_mainLayer->addChildAtPosition(swatch, Anchor::Center, ccp(16, -46));
        m_dyn.push_back(swatch);

        addBtn("Hide Blocks: " + onOff(c.hideBlocks), 104, c.hideBlocks ? kGreen : kGrey, 30, -108, -74, 0.4f);
        addBtn("Hide Slopes: " + onOff(c.hideSlopes), 104, c.hideSlopes ? kGreen : kGrey, 31, 0, -74, 0.4f);
        addBtn("Hide Hazards: " + onOff(c.hideHazards), 104, c.hideHazards ? kGreen : kGrey, 32, 108, -74, 0.4f);
    }

    void onTap(CCObject* sender) {
        int tag = static_cast<CCNode*>(sender)->getTag();
        Config& c = cfg();
        static int const layers[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 20, 30, 50, 99};
        switch (tag) {
        case 1: c.ext3d = !c.ext3d; break;
        case 2: c.detail = (c.detail + 1) % 3; break;
        case 3: c.pattern = (c.pattern + 1) % (kPatternCount + 1); break;
        case 4: {
            int n = static_cast<int>(sizeof(layers) / sizeof(layers[0]));
            int next = layers[0];
            for (int i = 0; i < n; ++i) {
                if (layers[i] > c.layer) { next = layers[i]; break; }
            }
            c.layer = next;
            break;
        }
        case 5: c.bgMode = (c.bgMode + 1) % 4; break;
        case 10: c.catBlocks = !c.catBlocks; break;
        case 11: c.catSlopes = !c.catSlopes; break;
        case 12: c.catSpikes = !c.catSpikes; break;
        case 13: c.catSaws = !c.catSaws; break;
        case 14: c.catOrbs = !c.catOrbs; break;
        case 20: c.custom = c.custom + 1 >= kCustomCount ? 0 : c.custom + 1; break;
        case 21: c.custom = -1; break;
        case 30: c.hideBlocks = !c.hideBlocks; break;
        case 31: c.hideSlopes = !c.hideSlopes; break;
        case 32: c.hideHazards = !c.hideHazards; break;
        default: break;
        }
        saveCfg();
        // rebuild on the next frame: never delete the pressed button inside its own callback
        this->scheduleOnce(schedule_selector(SettingsPopup::doRebuild), 0.f);
    }

    void doRebuild(float) { this->rebuild(); }

public:
    static SettingsPopup* create() {
        auto ret = new SettingsPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ---------------------------------------------------------------------------
//  Main popup
// ---------------------------------------------------------------------------

class DecoPopup : public Popup {
protected:
    EditorUI* m_ui = nullptr;
    std::vector<CCNode*> m_dyn;
    int m_seenVersion = 0;

    bool init(EditorUI* ui) {
        if (!Popup::init(400.f, 272.f)) return false;
        m_ui = ui;
        this->setTitle("Auto Deco Studio");
        m_seenVersion = cfgVersion();
        this->rebuild();
        this->schedule(schedule_selector(DecoPopup::tick), 0.2f);
        return true;
    }

    void tick(float) {
        if (m_seenVersion != cfgVersion()) {
            m_seenVersion = cfgVersion();
            this->rebuild();
        }
    }

    void clearDyn() {
        for (auto n : m_dyn) n->removeFromParent();
        m_dyn.clear();
    }

    void addBtn(ButtonSprite* spr, SEL_MenuHandler cb, int tag, float x, float y) {
        auto btn = CCMenuItemSpriteExtra::create(spr, this, cb);
        btn->setTag(tag);
        m_buttonMenu->addChildAtPosition(btn, Anchor::Center, ccp(x, y));
        m_dyn.push_back(btn);
    }

    void addLabel(std::string const& text, char const* font, float scale, float x, float y, ccColor3B col = {255, 255, 255}) {
        auto lbl = CCLabelBMFont::create(text.c_str(), font);
        lbl->setScale(scale);
        lbl->setColor(col);
        m_mainLayer->addChildAtPosition(lbl, Anchor::Center, ccp(x, y));
        m_dyn.push_back(lbl);
    }

    void rebuild() {
        clearDyn();
        m_seenVersion = cfgVersion();
        Config const& c = cfg();
        auto const& styles = allStyles();
        auto const& st = styles[c.style];

        // style selector row
        auto left = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        auto right = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        if (left && right) {
            right->setFlipX(true);
            left->setScale(0.7f);
            right->setScale(0.7f);
            auto lb = CCMenuItemSpriteExtra::create(left, this, menu_selector(DecoPopup::onPrev));
            auto rb = CCMenuItemSpriteExtra::create(right, this, menu_selector(DecoPopup::onNext));
            m_buttonMenu->addChildAtPosition(lb, Anchor::Center, ccp(-125, 92));
            m_buttonMenu->addChildAtPosition(rb, Anchor::Center, ccp(125, 92));
            m_dyn.push_back(lb);
            m_dyn.push_back(rb);
        }
        addLabel(std::string("Style: ") + st.name, "bigFont.fnt", 0.5f, 0, 92);
        addBtn(mk("All", 38, kGrey, 0.5f, 22.f), menu_selector(DecoPopup::onAll), 0, 165, 92);

        // quick style buttons
        for (int i = 0; i < 7; ++i) {
            addBtn(mk(styles[i].name, 50, c.style == i ? kGreen : kGrey, 0.38f, 22.f), menu_selector(DecoPopup::onQuick), i,
                   (i - 3) * 54.f, 66);
        }

        // description + summary
        addLabel(st.desc, "chatFont.fnt", 0.6f, 0, 42);
        std::string info = std::string("Pattern: ") + (c.pattern == 0 ? "Auto" : patternName(c.pattern - 1)) +
                           " | 3D: " + onOff(c.ext3d) + " | Detail: " + detailName(c.detail) +
                           " | Colour: " + (c.custom < 0 ? "Default" : customColorName(c.custom)) +
                           " | BG: " + (c.bgOn ? bgModeName(c.bgMode) : "OFF");
        addLabel(info, "chatFont.fnt", 0.5f, 0, 28, {150, 170, 210});

        // preview panel
        auto panel = CCLayerColor::create(ccc4(8, 10, 16, 255), 350.f, 80.f);
        panel->ignoreAnchorPointForPosition(false);
        panel->setAnchorPoint(ccp(0.5f, 0.5f));
        auto draw = CCDrawNode::create();
        drawPreview(draw, c);
        panel->addChild(draw);
        m_mainLayer->addChildAtPosition(panel, Anchor::Center, ccp(0, -22));
        m_dyn.push_back(panel);

        // bottom row
        addBtn(mk("Settings", 66, kGrey, 0.5f), menu_selector(DecoPopup::onSettings), 0, -160, -104);
        addBtn(mk(std::string("BG: ") + (c.bgOn ? "ON" : "OFF"), 56, c.bgOn ? kGreen : kGrey, 0.5f), menu_selector(DecoPopup::onBgToggle), 0, -92, -104);
        addBtn(mk("BG Style", 66, kGrey, 0.5f), menu_selector(DecoPopup::onBgStyle), 0, -26, -104);
        addBtn(mk("Clear Deco", 74, kRed, 0.5f), menu_selector(DecoPopup::onClear), 0, 50, -104);
        addBtn(mk("Decorate!", 82, kGreen, 0.55f), menu_selector(DecoPopup::onDecorate), 0, 146, -104);
    }

    void requestRebuild() { this->scheduleOnce(schedule_selector(DecoPopup::doRebuild), 0.f); }
    void doRebuild(float) { this->rebuild(); }

    void changeStyle(int delta) {
        int n = static_cast<int>(allStyles().size());
        cfg().style = ((cfg().style + delta) % n + n) % n;
        saveCfg();
        requestRebuild();
    }

    void onPrev(CCObject*) { changeStyle(-1); }
    void onNext(CCObject*) { changeStyle(1); }

    void onQuick(CCObject* sender) {
        cfg().style = static_cast<CCNode*>(sender)->getTag();
        saveCfg();
        requestRebuild();
    }

    void onAll(CCObject*) {
        if (auto p = AllStylesPopup::create()) p->show();
    }

    void onSettings(CCObject*) {
        if (auto p = SettingsPopup::create()) p->show();
    }

    void onBgToggle(CCObject*) {
        cfg().bgOn = !cfg().bgOn;
        saveCfg();
        requestRebuild();
    }

    void onBgStyle(CCObject*) {
        cfg().bgMode = (cfg().bgMode + 1) % 4;
        cfg().bgOn = true;
        saveCfg();
        requestRebuild();
    }

    void onClear(CCObject*) {
        auto ui = m_ui;
        createQuickPopup("Clear Deco", "Remove <cr>all</c> decoration made by Auto Deco Studio in this level?", "Cancel", "Clear",
                         [ui](FLAlertLayer*, bool btn2) {
                             if (!btn2) return;
                             auto lel = LevelEditorLayer::get();
                             auto r = clearDeco(lel, ui);
                             Notification::create(r.msg, r.ok ? NotificationIcon::Success : NotificationIcon::Warning, 2.5f)->show();
                         });
    }

    void onDecorate(CCObject*) {
        auto lel = LevelEditorLayer::get();
        auto r = decorate(lel, m_ui);
        Notification::create(r.msg, r.ok ? NotificationIcon::Success : NotificationIcon::Warning, 3.f)->show();
        if (r.ok) this->keyBackClicked();
    }

public:
    static DecoPopup* create(EditorUI* ui) {
        auto ret = new DecoPopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

} // namespace

namespace deco {

void openStudio(EditorUI* ui) {
    if (!ui) return;
    if (auto p = DecoPopup::create(ui)) p->show();
}

} // namespace deco
