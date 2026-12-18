// No End Screen + No End Shake
#include <Geode/Geode.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

// ---------- No End Screen (из NoEndScreen.cpp) ----------
class $modify(NoEndScreenLayer, EndLevelLayer) {
    void customSetup() {
        EndLevelLayer::customSetup();
        if (!Mod::get()->getSettingValue<bool>("no-end-screen")) return;
        this->setVisible(false);
        this->schedule(schedule_selector(NoEndScreenLayer::keepHidden));
    }

    void keepHidden(float) {
        if (!Mod::get()->getSettingValue<bool>("no-end-screen")) {
            // Функцию выключили на лету: возвращаем окно.
            this->unschedule(schedule_selector(NoEndScreenLayer::keepHidden));
            this->setVisible(true);
            return;
        }
        this->setVisible(false);
    }
};

// ---------- No End Shake ----------
// Флаг "уровень пройден" ставим в PlayLayer::levelComplete, сбрасываем при рестарте.
// После этого подавляем только shakeCamera: сама анимация затягивания иконки
// и завершение уровня не трогаются.
class $modify(NoEndShakePL, PlayLayer) {
    struct Fields {
        bool m_levelEnding = false;
    };

    void levelComplete() {
        m_fields->m_levelEnding = true;
        PlayLayer::levelComplete();
    }

    void resetLevel() override {
        m_fields->m_levelEnding = false;
        PlayLayer::resetLevel();
    }
};

class $modify(NoEndShakeGJBGL, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (Mod::get()->getSettingValue<bool>("no-end-shake")) {
            if (auto* pl = typeinfo_cast<PlayLayer*>(this)) {
                auto* hook = static_cast<NoEndShakePL*>(pl);
                if (hook->m_fields->m_levelEnding) return;
            }
        }
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }
};
