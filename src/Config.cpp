#include "Config.hpp"
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace showcase::config {
    static HitboxConfig s_cfg;

    static ccColor4F toF(ccColor4B c) {
        return ccc4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f);
    }

    void refresh() {
        auto* mod = Mod::get();
        if (!mod) return;
        auto& c = s_cfg;

        c.enabled = mod->getSettingValue<bool>("show-hitboxes");
        c.trail = mod->getSettingValue<bool>("hitbox-trail");
        c.stopAtEnd = mod->getSettingValue<bool>("trail-stop-at-end");
        c.showMain = mod->getSettingValue<bool>("show-main");
        c.showInner = mod->getSettingValue<bool>("show-inner");
        c.showCircle = mod->getSettingValue<bool>("show-circle");
        c.showRotated = mod->getSettingValue<bool>("show-rotated");
        c.showFill = mod->getSettingValue<bool>("show-fill");

        // Защита от <= 0 / NaN / inf: иначе interval = 1 / tps ломается.
        double tps = mod->getSettingValue<double>("trail-tps");
        c.trailTps = (std::isfinite(tps) && tps > 0.0) ? tps : 240.0;

        int64_t len = mod->getSettingValue<int64_t>("trail-length");
        c.trailLength = len < 1 ? 1 : static_cast<std::size_t>(len);

        float border = static_cast<float>(mod->getSettingValue<double>("border-size"));
        c.border = std::isfinite(border) ? std::max(border, 0.1f) : 0.35f;

        c.player = toF(mod->getSettingValue<ccColor4B>("color-player"));
        c.inner = toF(mod->getSettingValue<ccColor4B>("color-inner"));
        c.rotated = toF(mod->getSettingValue<ccColor4B>("color-rotated"));
        c.solid = toF(mod->getSettingValue<ccColor4B>("color-solid"));
        c.hazard = toF(mod->getSettingValue<ccColor4B>("color-hazard"));
        c.trigger = toF(mod->getSettingValue<ccColor4B>("color-trigger"));
        c.passable = toF(mod->getSettingValue<ccColor4B>("color-passable"));
        c.other = toF(mod->getSettingValue<ccColor4B>("color-other"));
    }

    HitboxConfig const& get() {
        return s_cfg;
    }
}
