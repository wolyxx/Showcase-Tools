#pragma once
#include "BasePopup.hpp"
#include <array>

namespace showcase::ui {
    // Окно настроек Show Hitboxes: три вкладки (Trail / Parts / Colors).
    class HitboxSettingsPopup : public BasePopup {
    protected:
        struct Page {
            std::vector<cocos2d::CCNode*> nodes;        // подписи, свотчи
            std::vector<cocos2d::CCMenuItem*> items;             // тогглеры
            std::vector<geode::TextInput*> inputs;      // поля ввода
        };
        std::array<Page, 3> m_pages;
        std::array<cocos2d::CCSprite*, 3> m_tabSprites{};
        std::vector<std::pair<std::string, cocos2d::CCLayerColor*>> m_swatches;
        cocos2d::CCLabelBMFont* m_tpsStatus = nullptr;

        bool setup();
        void buildTrailPage();
        void buildPartsPage();
        void buildColorsPage();
        void setPage(int index);
        void onTab(cocos2d::CCObject* sender);

        // Хелперы страниц
        void pageLabel(int page, char const* text, cocos2d::CCPoint local, float scale = 0.5f);
        void pageToggle(int page, char const* key, char const* text, cocos2d::CCPoint local);
        geode::TextInput* pageInput(int page, cocos2d::CCPoint local, float width, char const* filter, int maxChars);

    public:
        static HitboxSettingsPopup* create();
    };
}
