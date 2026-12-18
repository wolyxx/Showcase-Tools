#pragma once
#include "BasePopup.hpp"

namespace showcase::ui {
    // Главное окно: Show Hitboxes (+шестерёнка), No End Screen, No End Shake.
    class ShowcasePopup : public BasePopup {
    protected:
        bool setup();
        void onSettings(cocos2d::CCObject*);

    public:
        static ShowcasePopup* create();
        // Открыть окно поверх текущей сцены (с защитой от дублей).
        static void open();
    };
}
