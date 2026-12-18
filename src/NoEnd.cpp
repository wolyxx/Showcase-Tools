// No End Screen + No End Shake
#include <Geode/Geode.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <string_view>

#include "State.hpp"

using namespace geode::prelude;

// ---------- No End Screen ----------
// Раньше прятали весь EndLevelLayer целиком, из-за чего пропадала и надпись
// "Level Complete!". Теперь прячем всё, кроме узлов с этой надписью
// (и их родителей), а затемнение фона слоя обнуляем.
namespace {
    bool isKeeper(CCNode* n) {
        if (!n) return false;
        if (isSpriteFrameName(n, "GJ_levelComplete_001.png")) return true;
        if (auto* label = typeinfo_cast<CCLabelBMFont*>(n)) {
            std::string_view text = label->getString();
            if (text.find("omplete") != std::string_view::npos) return true;
        }
        return false;
    }

    bool hasKeeper(CCNode* n) {
        if (isKeeper(n)) return true;
        auto* children = n->getChildren();
        if (!children) return false;
        for (auto* obj : CCArrayExt<CCNode*>(children)) {
            if (hasKeeper(obj)) return true;
        }
        return false;
    }

    // n уже содержит keeper: оставляем видимой цепочку до него, остальное прячем.
    void filterChildren(CCNode* n) {
        auto* children = n->getChildren();
        if (!children) return;
        for (auto* child : CCArrayExt<CCNode*>(children)) {
            if (isKeeper(child)) {
                child->setVisible(true);
            } else if (hasKeeper(child)) {
                child->setVisible(true);
                filterChildren(child);
            } else {
                child->setVisible(false);
            }
        }
    }
}

class $modify(NoEndScreenLayer, EndLevelLayer) {
    void applyHide() {
        this->setVisible(true);
        this->setOpacity(0); // слой — CCLayerColor: убираем затемнение
        if (hasKeeper(this)) {
            filterChildren(this);
        } else {
            // Надпись не нашли: ведём себя как раньше и прячем окно целиком.
            this->setVisible(false);
        }
    }

    void customSetup() {
        EndLevelLayer::customSetup();
        if (!Mod::get()->getSettingValue<bool>("no-end-screen")) return;
        this->applyHide();
        this->schedule(schedule_selector(NoEndScreenLayer::keepHidden));
    }

    void keepHidden(float) {
        if (!Mod::get()->getSettingValue<bool>("no-end-screen")) {
            // Функцию выключили на лету: возвращаем окно.
            this->unschedule(schedule_selector(NoEndScreenLayer::keepHidden));
            this->setVisible(true);
            return;
        }
        this->applyHide();
    }
};

// ---------- No End Shake ----------
// Флаг "конец уровня" ставим как можно раньше (начало анимации затягивания,
// показ текста, levelComplete), сбрасываем при рестарте. Пока флаг стоит,
// подавляем shakeCamera. Сама анимация и завершение уровня не затрагиваются.
class $modify(NoEndShakePL, PlayLayer) {
    struct Fields {
        bool m_levelEnding = false;
    };

    void playEndAnimationToPos(CCPoint pos) {
        m_fields->m_levelEnding = true;
        showcase::g_levelEnding = true;
        PlayLayer::playEndAnimationToPos(pos);
    }

    void showCompleteText() {
        m_fields->m_levelEnding = true;
        showcase::g_levelEnding = true;
        PlayLayer::showCompleteText();
    }

    void levelComplete() {
        m_fields->m_levelEnding = true;
        showcase::g_levelEnding = true;
        PlayLayer::levelComplete();
    }

    void resetLevel() override {
        m_fields->m_levelEnding = false;
        showcase::g_levelEnding = false;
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
