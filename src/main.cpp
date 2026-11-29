#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include "Editor.hpp"

using namespace geode::prelude;

// Adds the Auto Deco Studio button to the level editor (below the grid button,
// left of the Copy / Paste column) and opens the studio popup.
class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        CCNode* icon = CCSprite::create("deco_icon.png"_spr);
        if (!icon) {
            icon = ButtonSprite::create("Deco");
        }

        auto winSize = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition(ccp(0, 0));

        auto btn = CCMenuItemSpriteExtra::create(icon, this, menu_selector(DecoEditorUI::onDecoStudio));
        btn->setPosition(ccp(winSize.width * 0.764f, winSize.height * 0.80f));
        menu->addChild(btn);
        this->addChild(menu, 100);
        return true;
    }

    void onDecoStudio(CCObject*) {
        deco::openStudio(this);
    }
};
