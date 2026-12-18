#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>
#include <vector>

// Базовое окно в стиле ванильной GD (GJ_square01 + goldFont + крестик).
// Наследуем FLAlertLayer напрямую, чтобы не зависеть от версии шаблона geode::Popup.
// Шрифты bigFont/goldFont не содержат кириллицы, поэтому надписи в GUI — латиницей.
namespace showcase::ui {
    class BasePopup : public FLAlertLayer {
    protected:
        cocos2d::CCSize m_size{};
        cocos2d::CCPoint m_origin{};
        std::vector<std::string> m_toggleKeys;

        bool initBase(cocos2d::CCSize size, char const* title) {
            if (!cocos2d::CCLayerColor::initWithColor({0, 0, 0, 150})) return false;

            m_size = size;
            auto win = cocos2d::CCDirector::sharedDirector()->getWinSize();
            m_origin = cocos2d::CCPoint{(win.width - size.width) / 2, (win.height - size.height) / 2};

            this->setTouchEnabled(true);
            this->setKeypadEnabled(true);

            m_mainLayer = cocos2d::CCLayer::create();
            this->addChild(m_mainLayer);

            auto bg = cocos2d::extension::CCScale9Sprite::create("GJ_square01.png", {0, 0, 80, 80});
            bg->setContentSize(size);
            bg->setPosition(win / 2);
            m_mainLayer->addChild(bg, -1);

            m_buttonMenu = cocos2d::CCMenu::create();
            m_buttonMenu->setPosition(0, 0);
            m_mainLayer->addChild(m_buttonMenu, 10);

            auto titleLabel = cocos2d::CCLabelBMFont::create(title, "goldFont.fnt");
            titleLabel->setScale(0.8f);
            titleLabel->setPosition(P(size.width / 2, size.height - 22));
            m_mainLayer->addChild(titleLabel);

            auto closeSpr = cocos2d::CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
            auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(BasePopup::onClose));
            closeBtn->setPosition(P(4, size.height - 4));
            m_buttonMenu->addChild(closeBtn);
            return true;
        }

        // Локальные координаты окна -> координаты экрана.
        cocos2d::CCPoint P(float x, float y) const {
            return {m_origin.x + x, m_origin.y + y};
        }

        cocos2d::CCLabelBMFont* addLabel(
            char const* text, cocos2d::CCPoint local, float scale = 0.5f,
            char const* font = "bigFont.fnt", bool leftAlign = true
        ) {
            auto label = cocos2d::CCLabelBMFont::create(text, font);
            label->setScale(scale);
            label->setAnchorPoint({leftAlign ? 0.f : 0.5f, 0.5f});
            label->setPosition(P(local.x, local.y));
            m_mainLayer->addChild(label, 5);
            return label;
        }

        // Переключатель, привязанный к bool-настройке мода.
        CCMenuItemToggler* addToggle(char const* key, cocos2d::CCPoint local) {
            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(BasePopup::onToggle), 0.6f
            );
            toggler->setTag(static_cast<int>(m_toggleKeys.size()));
            toggler->toggle(geode::Mod::get()->getSettingValue<bool>(key));
            toggler->setPosition(P(local.x, local.y));
            m_toggleKeys.emplace_back(key);
            m_buttonMenu->addChild(toggler);
            return toggler;
        }

        void onToggle(cocos2d::CCObject* sender) {
            auto* t = geode::cast::typeinfo_cast<CCMenuItemToggler*>(sender);
            if (!t) return;
            auto idx = static_cast<size_t>(t->getTag());
            if (idx >= m_toggleKeys.size()) return;
            // В колбэке isToggled() ещё хранит старое состояние.
            geode::Mod::get()->setSettingValue<bool>(m_toggleKeys[idx], !t->isToggled());
        }

        void onClose(cocos2d::CCObject*) {
            this->setKeypadEnabled(false);
            this->removeFromParentAndCleanup(true);
        }

        void keyBackClicked() override {
            this->onClose(nullptr);
        }
    };
}
