// Кнопка "Showcase" в меню паузы.
#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "ui/ShowcasePopup.hpp"

using namespace geode::prelude;

class $modify(ShowcasePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto menu = CCMenu::create();
        if (!menu) return;
        menu->setID("showcase-menu"_spr);
        menu->setPosition(0, 0);

        auto spr = ButtonSprite::create("Showcase", "bigFont.fnt", "GJ_button_01.png", 0.7f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ShowcasePauseLayer::onShowcase));
        btn->setID("showcase-button"_spr);

        auto win = CCDirector::sharedDirector()->getWinSize();
        btn->setPosition({70.f, win.height - 28.f});
        menu->addChild(btn);
        this->addChild(menu, 10);
    }

    void onShowcase(CCObject*) {
        showcase::ui::ShowcasePopup::open();
    }
};
