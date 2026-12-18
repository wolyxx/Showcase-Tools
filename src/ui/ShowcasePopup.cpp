#include "ShowcasePopup.hpp"
#include "HitboxSettingsPopup.hpp"

using namespace geode::prelude;

namespace showcase::ui {
    ShowcasePopup* ShowcasePopup::create() {
        auto ret = new ShowcasePopup();
        if (ret && ret->setup()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void ShowcasePopup::open() {
        auto* scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene) return;
        if (scene->getChildByID("showcase-popup"_spr)) return;
        if (auto* popup = ShowcasePopup::create()) {
            popup->setID("showcase-popup"_spr);
            popup->show();
        }
    }

    bool ShowcasePopup::setup() {
        if (!this->initBase({340, 220}, "Showcase Utilities")) return false;

        // Show Hitboxes + шестерёнка
        this->addLabel("Show Hitboxes", {60, 150});
        this->addToggle("show-hitboxes", {36, 150});

        auto gearSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        gearSpr->setScale(0.75f);
        auto gearBtn = CCMenuItemSpriteExtra::create(gearSpr, this, menu_selector(ShowcasePopup::onSettings));
        gearBtn->setPosition(this->P(300, 150));
        m_buttonMenu->addChild(gearBtn);

        this->addLabel("No End Screen", {60, 105});
        this->addToggle("no-end-screen", {36, 105});

        this->addLabel("No End Shake", {60, 60});
        this->addToggle("no-end-shake", {36, 60});

        this->addLabel("by wolyxx", {m_size.width / 2, 20}, 0.5f, "chatFont.fnt", false);
        return true;
    }

    void ShowcasePopup::onSettings(CCObject*) {
        if (auto* popup = HitboxSettingsPopup::create()) popup->show();
    }
}
