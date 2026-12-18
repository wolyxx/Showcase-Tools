// Интеграция с меню настроек Geode: переключатель "Open Showcase GUI".
// Включить -> Apply -> открывается окно, переключатель сам возвращается в OFF.
#include <Geode/Geode.hpp>

#include "ui/ShowcasePopup.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    listenForSettingChanges<bool>("open-gui", [](bool value) {
        if (!value) return;
        Mod::get()->setSettingValue<bool>("open-gui", false);
        showcase::ui::ShowcasePopup::open();
    });
}
