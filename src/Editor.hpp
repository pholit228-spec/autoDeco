#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include "Model.hpp"

namespace deco {

// persistent user configuration (saved with Mod::setSavedValue)
Config& cfg();
void saveCfg();
int cfgVersion();   // increases on every saveCfg()

struct Result {
    bool ok = false;
    std::string msg;
};

// decorate the current editor selection / remove everything this mod made
Result decorate(LevelEditorLayer* lel, EditorUI* ui);
Result clearDeco(LevelEditorLayer* lel, EditorUI* ui);

// UI entry point
void openStudio(EditorUI* ui);

} // namespace deco
