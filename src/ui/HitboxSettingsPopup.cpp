#include "HitboxSettingsPopup.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace geode::prelude;

namespace showcase::ui {
    // Разбор положительного числа. Пустой ввод, NaN, inf и значения <= 0 отклоняются.
    static bool parsePositive(std::string const& s, double& out) {
        if (s.empty()) return false;
        char* end = nullptr;
        errno = 0;
        double v = std::strtod(s.c_str(), &end);
        if (errno != 0 || end == s.c_str() || *end != '\0') return false;
        if (!std::isfinite(v) || v <= 0.0) return false;
        out = v;
        return true;
    }

    // "RRGGBB" или "RRGGBBAA" (с необязательным '#').
    static bool parseHex(std::string s, ccColor4B& out) {
        if (!s.empty() && s[0] == '#') s.erase(0, 1);
        if (s.size() != 6 && s.size() != 8) return false;
        char* end = nullptr;
        unsigned long v = std::strtoul(s.c_str(), &end, 16);
        if (end == s.c_str() || *end != '\0') return false;
        if (s.size() == 6) v = (v << 8) | 0xFF;
        out = {
            static_cast<GLubyte>((v >> 24) & 0xFF), static_cast<GLubyte>((v >> 16) & 0xFF),
            static_cast<GLubyte>((v >> 8) & 0xFF), static_cast<GLubyte>(v & 0xFF)
        };
        return true;
    }

    static std::string toHex(ccColor4B c) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02X%02X%02X%02X", c.r, c.g, c.b, c.a);
        return buf;
    }

    static std::string numToString(double v) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.10g", v);
        return buf;
    }

    HitboxSettingsPopup* HitboxSettingsPopup::create() {
        auto ret = new HitboxSettingsPopup();
        if (ret && ret->setup()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool HitboxSettingsPopup::setup() {
        if (!this->initBase({420, 260}, "Show Hitboxes Settings")) return false;

        // Вкладки
        char const* names[3] = {"Trail", "Parts", "Colors"};
        for (int i = 0; i < 3; ++i) {
            auto spr = ButtonSprite::create(names[i], 90, true, "bigFont.fnt", "GJ_button_01.png", 28.f, 0.6f);
            m_tabSprites[i] = spr;
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(HitboxSettingsPopup::onTab));
            btn->setTag(i);
            btn->setPosition(this->P(95.f + 115.f * i, 205));
            m_buttonMenu->addChild(btn);
        }

        // Все страницы строим до show(), чтобы тач-приоритеты применились ко всем элементам.
        this->buildTrailPage();
        this->buildPartsPage();
        this->buildColorsPage();
        this->setPage(0);
        return true;
    }

    void HitboxSettingsPopup::onTab(CCObject* sender) {
        if (auto* node = typeinfo_cast<CCNode*>(sender)) this->setPage(node->getTag());
    }

    void HitboxSettingsPopup::setPage(int index) {
        for (int p = 0; p < 3; ++p) {
            bool active = p == index;
            for (auto* n : m_pages[p].nodes) n->setVisible(active);
            for (auto* i : m_pages[p].items) { i->setVisible(active); i->setEnabled(active); }
            for (auto* t : m_pages[p].inputs) { t->setVisible(active); t->setEnabled(active); }
            if (m_tabSprites[p]) m_tabSprites[p]->setColor(active ? ccColor3B{255, 255, 255} : ccColor3B{140, 140, 140});
        }
    }

    void HitboxSettingsPopup::pageLabel(int page, char const* text, CCPoint local, float scale) {
        m_pages[page].nodes.push_back(this->addLabel(text, local, scale));
    }

    void HitboxSettingsPopup::pageToggle(int page, char const* key, char const* text, CCPoint local) {
        auto* t = this->addToggle(key, local);
        m_pages[page].items.push_back(t);
        pageLabel(page, text, {local.x + 22, local.y});
    }

    TextInput* HitboxSettingsPopup::pageInput(int page, CCPoint local, float width, char const* filter, int maxChars) {
        auto* input = TextInput::create(width, "", "bigFont.fnt");
        input->setFilter(filter);
        input->setMaxCharCount(maxChars);
        input->setPosition(this->P(local.x, local.y));
        m_mainLayer->addChild(input, 6);
        m_pages[page].inputs.push_back(input);
        return input;
    }

    // ---------- Trail ----------
    void HitboxSettingsPopup::buildTrailPage() {
        auto* mod = Mod::get();
        pageToggle(0, "hitbox-trail", "Hitbox Trail", {40, 165});
        pageToggle(0, "trail-stop-at-end", "Stop at End", {250, 165});

        pageLabel(0, "Trail TPS", {30, 125});
        auto* tps = pageInput(0, {300, 125}, 150.f, "0123456789.", 12);
        tps->setString(numToString(mod->getSettingValue<double>("trail-tps")), false);

        m_tpsStatus = CCLabelBMFont::create("any number > 0", "chatFont.fnt");
        m_tpsStatus->setScale(0.6f);
        m_tpsStatus->setPosition(this->P(300, 100));
        m_mainLayer->addChild(m_tpsStatus, 6);
        m_pages[0].nodes.push_back(m_tpsStatus);

        tps->setCallback([this](std::string const& text) {
            double v = 0;
            bool ok = parsePositive(text, v);
            if (ok) Mod::get()->setSettingValue<double>("trail-tps", v);
            if (m_tpsStatus) {
                m_tpsStatus->setString(ok ? "OK" : "enter a number > 0");
                m_tpsStatus->setColor(ok ? ccColor3B{120, 255, 120} : ccColor3B{255, 100, 100});
            }
        });

        pageLabel(0, "Trail Length", {30, 70});
        auto* len = pageInput(0, {300, 70}, 150.f, "0123456789", 6);
        len->setString(std::to_string(mod->getSettingValue<int64_t>("trail-length")), false);
        len->setCallback([](std::string const& text) {
            double v = 0;
            if (!parsePositive(text, v) || v < 1.0) return;
            Mod::get()->setSettingValue<int64_t>("trail-length", static_cast<int64_t>(std::min(v, 100000.0)));
        });

        auto* hint = this->addLabel(
            "If Trail TPS is above the game TPS, points are interpolated between ticks.",
            {m_size.width / 2, 28}, 0.5f, "chatFont.fnt", false
        );
        m_pages[0].nodes.push_back(hint);
    }

    // ---------- Parts ----------
    void HitboxSettingsPopup::buildPartsPage() {
        pageToggle(1, "show-main", "Main", {40, 165});
        pageToggle(1, "show-inner", "Inner", {40, 125});
        pageToggle(1, "show-circle", "Circle", {40, 85});
        pageToggle(1, "show-rotated", "Rotated", {230, 165});
        pageToggle(1, "show-fill", "Fill", {230, 125});

        pageLabel(1, "Border size", {30, 40});
        auto* border = pageInput(1, {300, 40}, 150.f, "0123456789.", 6);
        border->setString(numToString(Mod::get()->getSettingValue<double>("border-size")), false);
        border->setCallback([](std::string const& text) {
            double v = 0;
            if (!parsePositive(text, v)) return;
            Mod::get()->setSettingValue<double>("border-size", std::clamp(v, 0.1, 5.0));
        });
    }

    // ---------- Colors ----------
    void HitboxSettingsPopup::buildColorsPage() {
        struct Entry { char const* key; char const* name; };
        static constexpr Entry entries[8] = {
            {"color-player", "Player"}, {"color-inner", "Inner"},
            {"color-rotated", "Rotated"}, {"color-solid", "Solid"},
            {"color-hazard", "Hazard"}, {"color-trigger", "Trigger"},
            {"color-passable", "Passable"}, {"color-other", "Other"},
        };

        for (int i = 0; i < 8; ++i) {
            int col = i % 2;
            int row = i / 2;
            float x0 = 22.f + col * 200.f;
            float y = 165.f - row * 38.f;

            std::string key = entries[i].key;
            auto current = Mod::get()->getSettingValue<ccColor4B>(key);

            auto* swatch = CCLayerColor::create({current.r, current.g, current.b, current.a}, 22, 22);
            swatch->setPosition(this->P(x0, y - 11));
            m_mainLayer->addChild(swatch, 5);
            m_pages[2].nodes.push_back(swatch);

            pageLabel(2, entries[i].name, {x0 + 30, y}, 0.4f);

            auto* input = pageInput(2, {x0 + 150, y}, 90.f, "0123456789abcdefABCDEF#", 9);
            input->setString(toHex(current), false);
            input->setCallback([key, swatch](std::string const& text) {
                ccColor4B c;
                if (!parseHex(text, c)) return;
                Mod::get()->setSettingValue<ccColor4B>(key, c);
                swatch->setColor({c.r, c.g, c.b});
                swatch->setOpacity(c.a);
            });
        }

        auto* hint = this->addLabel(
            "Hex: RRGGBB or RRGGBBAA. The same colors are in Geode mod settings.",
            {m_size.width / 2, 28}, 0.5f, "chatFont.fnt", false
        );
        m_pages[2].nodes.push_back(hint);
    }
}
