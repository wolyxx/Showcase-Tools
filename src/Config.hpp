#pragma once
#include <Geode/Geode.hpp>
#include <cstddef>

// Кэш настроек мода. Физический тик может идти 100 000 раз в секунду,
// поэтому горячие пути читают только эту структуру, а не Mod::getSettingValue.
namespace showcase {
    struct HitboxConfig {
        bool enabled = false;
        bool trail = false;
        bool stopAtEnd = true;   // не писать трейл во время анимации конца уровня
        bool showMain = true;
        bool showInner = true;
        bool showCircle = true;
        bool showRotated = true;
        bool showFill = false;
        double trailTps = 240.0;     // всегда > 0 и конечное
        std::size_t trailLength = 240; // всегда >= 1
        float border = 0.35f;

        cocos2d::ccColor4F player{1, 0.2f, 0.2f, 0.8f};
        cocos2d::ccColor4F inner{0.2f, 0.4f, 1, 0.8f};
        cocos2d::ccColor4F rotated{0.5f, 0, 0, 0.7f};
        cocos2d::ccColor4F solid{0, 0.247f, 1, 1};
        cocos2d::ccColor4F hazard{1, 0, 0, 1};
        cocos2d::ccColor4F trigger{1, 0, 0.9f, 1};
        cocos2d::ccColor4F passable{0, 1, 1, 1};
        cocos2d::ccColor4F other{0, 1, 0, 1};
    };

    namespace config {
        // Перечитать настройки из Mod (вызывается раз в кадр отрисовки).
        void refresh();
        HitboxConfig const& get();
    }
}
