// Хитбоксы + трейл с независимым Trail TPS.
// Основано на ShowHitboxes.cpp (wolyxx).
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <array>
#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>

#include "Config.hpp"
#include "State.hpp"

using namespace geode::prelude;

namespace showcase {
    // Одна точка трейла: основной, внутренний и повёрнутый (oriented) боксы.
    struct TrailPoint {
        CCRect main;
        CCRect inner;
        std::array<CCPoint, 4> rotated{};
        bool hasRotated = false;
    };

    static TrailPoint snapshot(PlayerObject* p) {
        TrailPoint t;
        t.main = p->getObjectRect();
        t.inner = p->getObjectRect(0.3f, 0.3f);
        if (auto* box = p->m_orientedBox) {
            for (int i = 0; i < 4; ++i) t.rotated[i] = box->m_corners[i];
            t.hasRotated = true;
        }
        return t;
    }

    // Интерполяция между двумя снимками (prev -> cur), t в [0, 1].
    // Форму берём у cur и только сдвигаем её по траектории: так повёрнутые боксы
    // не "схлопываются" (как при линейной интерполяции углов), а размеры не плывут.
    static TrailPoint lerpTrail(TrailPoint const& a, TrailPoint const& b, float t) {
        float dx = b.main.origin.x - a.main.origin.x;
        float dy = b.main.origin.y - a.main.origin.y;
        bool sameSize = std::fabs(a.main.size.width - b.main.size.width) < 0.5f
            && std::fabs(a.main.size.height - b.main.size.height) < 0.5f;
        // Телепорт / портал / смена режима: не размазываем трейл через весь экран.
        if (dx * dx + dy * dy > 60.f * 60.f || !sameSize) return t < 1.f ? a : b;

        float ox = dx * (t - 1.f);
        float oy = dy * (t - 1.f);
        TrailPoint r = b;
        r.main.origin.x += ox;  r.main.origin.y += oy;
        r.inner.origin.x += ox; r.inner.origin.y += oy;
        if (r.hasRotated) {
            for (auto& c : r.rotated) { c.x += ox; c.y += oy; }
        }
        return r;
    }

    // Добавляет n точек между prev и cur (последняя точка == cur).
    // В буфере всё равно хранится не больше maxLen, поэтому лишнее не считаем.
    static void pushInterpolated(
        std::deque<TrailPoint>& dq, TrailPoint const& prev, TrailPoint const& cur, std::size_t n, std::size_t maxLen
    ) {
        std::size_t m = std::min(n, maxLen);
        for (std::size_t k = n - m + 1; k <= n; ++k) {
            dq.push_back(lerpTrail(prev, cur, static_cast<float>(k) / static_cast<float>(n)));
        }
        while (dq.size() > maxLen) dq.pop_front();
    }

    static ccColor4F withAlpha(ccColor4F c, float a) {
        return ccc4f(c.r, c.g, c.b, a);
    }

    static void forEachObject(GJBaseGameLayer const* game, std::function<void(GameObject*)> const& callback) {
        int count = game->m_sections.empty() ? -1 : game->m_sections.size();
        for (int i = game->m_leftSectionIndex; i <= game->m_rightSectionIndex && i < count; ++i) {
            auto leftSection = game->m_sections[i];
            if (!leftSection) continue;

            auto leftSectionSize = leftSection->size();
            for (int j = game->m_bottomSectionIndex; j <= game->m_topSectionIndex && j < leftSectionSize; ++j) {
                auto section = leftSection->at(j);
                if (!section) continue;

                auto sectionSize = game->m_sectionSizes[i]->at(j);
                for (int k = 0; k < sectionSize; ++k) {
                    auto obj = section->at(k);
                    if (!obj) continue;

                    callback(obj);
                }
            }
        }
    }

    static void drawRotatedRect(CCDrawNode* node, CCPoint const* corners, ccColor4F const& color, float width) {
        for (int i = 0; i < 4; i++) {
            node->drawSegment(corners[i], corners[(i + 1) % 4], width, color);
        }
    }

    static void drawRect(
        CCDrawNode* node, CCRect const& rect, ccColor4F const& fill, float borderWidth, ccColor4F const& border
    ) {
        float inset = borderWidth;

        if (fill.a > 0) {
            std::array<CCPoint, 4> v = {
                CCPoint{rect.getMinX(), rect.getMinY()},
                CCPoint{rect.getMinX(), rect.getMaxY()},
                CCPoint{rect.getMaxX(), rect.getMaxY()},
                CCPoint{rect.getMaxX(), rect.getMinY()}
            };
            node->drawPolygon(v.data(), v.size(), fill, 0, fill);
        }

        float x0 = rect.getMinX() + inset, x1 = rect.getMaxX() - inset;
        float y0 = rect.getMinY() + inset, y1 = rect.getMaxY() - inset;
        node->drawSegment({x0, y0}, {x1, y0}, borderWidth, border);
        node->drawSegment({x0, y1}, {x1, y1}, borderWidth, border);
        node->drawSegment({x0, y0}, {x0, y1}, borderWidth, border);
        node->drawSegment({x1, y0}, {x1, y1}, borderWidth, border);
    }

    static float getObjectRadius(GameObject const* obj) {
        return std::max(obj->m_scaleX, obj->m_scaleY) * obj->m_objectRadius;
    }

    // Прямоугольник/oriented box объекта. Флаги "dirty" возвращаем как были,
    // чтобы отрисовка не влияла на физику.
    static void drawObjectBox(
        CCDrawNode* node, GameObject* obj, ccColor4F const& fill, float border, ccColor4F const& color
    ) {
        if (auto* box = obj->m_orientedBox) {
            node->drawPolygon(box->m_corners.data(), 4, fill, border, color);
        } else {
            auto dirty = obj->m_isObjectRectDirty;
            auto offset = obj->m_boxOffsetCalculated;
            drawRect(node, obj->getObjectRect(), fill, border, color);
            obj->m_isObjectRectDirty = dirty;
            obj->m_boxOffsetCalculated = offset;
        }
    }

    class $modify(ShowHitboxesGJBGLHook, GJBaseGameLayer) {
        struct Fields {
            CCDrawNode* m_drawNode = nullptr;
            double m_trailAccumulator = 0.0; // накопитель времени для Trail TPS
            std::deque<TrailPoint> m_trail1;
            std::deque<TrailPoint> m_trail2;
            TrailPoint m_prev1;      // снимок прошлого физического тика (для интерполяции)
            TrailPoint m_prev2;
            bool m_hasPrev = false;
        };

        void createDrawNode() {
            if (!m_debugDrawNode) return;
            auto* parent = m_debugDrawNode->getParent();
            if (!parent) return;

            auto* drawNode = CCDrawNode::create();
            if (!drawNode) return;
            drawNode->setBlendFunc({GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA});
            drawNode->setID("hitboxes"_spr);
            drawNode->m_bUseArea = false;
            parent->addChild(drawNode, 1402);

            m_fields->m_drawNode = drawNode;
            resetTrail();
        }

        // Очистка буферов трейла и накопителя времени.
        void resetTrail() {
            m_fields->m_trail1.clear();
            m_fields->m_trail2.clear();
            m_fields->m_trailAccumulator = 0.0;
            m_fields->m_hasPrev = false;
        }

        // Запись трейла идёт здесь (физический тик), но только по накопителю
        // времени с частотой Trail TPS. Сама отрисовка — в visitHitboxes().
        void processCommands(float dt, bool isHalfTick, bool isLastTick) {
            GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

            auto const& cfg = config::get();
            if (!cfg.enabled || !cfg.trail) return;
            if (!m_player1 || m_player1->m_isDead) return;
            if (cfg.stopAtEnd && g_levelEnding) return;
            if (!std::isfinite(dt) || dt <= 0.f) return;

            m_fields->m_trailAccumulator += static_cast<double>(dt);

            double interval = 1.0 / cfg.trailTps; // trailTps > 0 гарантирован в Config
            double count = std::floor(m_fields->m_trailAccumulator / interval);
            // Снимки делаем только когда точка реально нужна: при 100 000 TPS это
            // экономит почти всю нагрузку. Если Trail TPS выше физики, count >= 1
            // на каждом тике, и prev всегда свежий.
            if (!(count >= 1.0) || !std::isfinite(count)) return;

            m_fields->m_trailAccumulator -= count * interval;
            auto n = static_cast<std::size_t>(std::min(count, 1.0e7));

            auto cur1 = snapshot(m_player1);
            bool dual = m_gameState.m_isDualMode && m_player2;
            auto cur2 = dual ? snapshot(m_player2) : TrailPoint{};
            if (!m_fields->m_hasPrev) {
                m_fields->m_prev1 = cur1;
                m_fields->m_prev2 = cur2;
                m_fields->m_hasPrev = true;
            }

            // Если Trail TPS выше физики, точки интерполируются между тиками.
            pushInterpolated(m_fields->m_trail1, m_fields->m_prev1, cur1, n, cfg.trailLength);
            if (dual) pushInterpolated(m_fields->m_trail2, m_fields->m_prev2, cur2, n, cfg.trailLength);

            m_fields->m_prev1 = cur1;
            m_fields->m_prev2 = cur2;
        }

        void visitHitboxes() {
            config::refresh();
            auto const& cfg = config::get();

            auto* drawNode = m_fields->m_drawNode;
            if (!drawNode) return;

            drawNode->clear();

            if (!cfg.enabled || !cfg.trail) resetTrail();
            if (!cfg.enabled) return;

            float fillA = cfg.showFill ? 0.15f : 0.0f;
            float border = cfg.border;

            auto solidFill = withAlpha(cfg.solid, fillA);
            auto hazardFill = withAlpha(cfg.hazard, fillA);
            auto passableFill = withAlpha(cfg.passable, fillA);
            auto otherFill = withAlpha(cfg.other, fillA);
            auto triggerFill = withAlpha(cfg.trigger, fillA);
            auto playerFill = withAlpha(cfg.player, fillA);
            auto innerFill = withAlpha(cfg.inner, fillA);
            auto rotatedFill = withAlpha(cfg.rotated, fillA);

            const auto visitObject = [&](GameObject* obj) {
                if (obj->m_objectType == GameObjectType::Decoration || !obj->m_isActivated || obj->m_isGroupDisabled)
                    return;

                switch (obj->m_objectType) {
                    default: {
                        if (obj->m_objectType == GameObjectType::Modifier) {
                            if (!static_cast<EffectGameObject*>(obj)->m_isTouchTriggered) return;
                            return drawObjectBox(drawNode, obj, triggerFill, border, cfg.trigger);
                        }
                        if (obj == m_player1 || obj == m_player2) return;
                        drawObjectBox(drawNode, obj, otherFill, border, cfg.other);
                        break;
                    }
                    case GameObjectType::Solid: {
                        bool pass = obj->m_isPassable;
                        drawRect(
                            drawNode, obj->getObjectRect(),
                            pass ? passableFill : solidFill, border,
                            pass ? cfg.passable : cfg.solid
                        );
                        break;
                    }
                    case GameObjectType::Slope: {
                        auto rect = obj->getObjectRect();
                        std::array vertices = {
                            CCPoint{rect.getMinX(), rect.getMinY()},
                            CCPoint{rect.getMinX(), rect.getMaxY()},
                            CCPoint{rect.getMaxX(), rect.getMinY()},
                        };
                        CCPoint topRight{rect.getMaxX(), rect.getMaxY()};
                        switch (obj->m_slopeDirection) {
                            case 0: case 7: vertices[1] = topRight; break;
                            case 1: case 5: vertices[0] = topRight; break;
                            case 3: case 6: vertices[2] = topRight; break;
                            default: break;
                        }
                        drawNode->drawPolygon(
                            vertices.data(), vertices.size(),
                            obj->m_isPassable ? passableFill : solidFill,
                            border, obj->m_isPassable ? cfg.passable : cfg.solid
                        );
                        break;
                    }
                    case GameObjectType::AnimatedHazard:
                    case GameObjectType::Hazard: {
                        if (obj == m_anticheatSpike) break;
                        if (auto radius = getObjectRadius(obj); radius > 0) {
                            drawNode->drawCircle(obj->getPosition(), radius, hazardFill, border, cfg.hazard, 16);
                        } else {
                            drawObjectBox(drawNode, obj, hazardFill, border, cfg.hazard);
                        }
                        break;
                    }
                    case GameObjectType::CollisionObject: break;
                }
            };

            forEachObject(this, visitObject);

            // Трейл: как в оригинале — сначала все основные боксы, потом все внутренние
            // (иначе при плотных точках внешние линии перекрывают внутренний хитбокс).
            if (cfg.trail) {
                std::deque<TrailPoint> const* trails[2] = {&m_fields->m_trail1, &m_fields->m_trail2};
                if (cfg.showMain) {
                    for (auto const* tr : trails)
                        for (auto const& t : *tr) drawRect(drawNode, t.main, playerFill, border, cfg.player);
                }
                if (cfg.showInner) {
                    for (auto const* tr : trails)
                        for (auto const& t : *tr) drawRect(drawNode, t.inner, innerFill, border, cfg.inner);
                }
                if (cfg.showRotated) {
                    for (auto const* tr : trails)
                        for (auto const& t : *tr)
                            if (t.hasRotated) drawRotatedRect(drawNode, t.rotated.data(), cfg.rotated, border);
                }
            }

            // Хитбоксы игроков.
            const auto drawPlayer = [&](PlayerObject* player) {
                if (!player) return;

                if (cfg.showRotated && player->m_orientedBox) {
                    drawRotatedRect(drawNode, player->m_orientedBox->m_corners.data(), cfg.rotated, border);
                }
                if (cfg.showMain) {
                    drawRect(drawNode, player->getObjectRect(), playerFill, border, cfg.player);
                }
                if (cfg.showInner) {
                    drawRect(drawNode, player->getObjectRect(0.3f, 0.3f), innerFill, border, cfg.inner);
                }
                if (cfg.showCircle) {
                    auto radius = getObjectRadius(player);
                    if (radius > 0) {
                        auto insetRadius = radius - (border / 2.0f);
                        if (insetRadius > 0) {
                            drawNode->drawCircle(player->getPosition(), insetRadius, ccc4f(0, 0, 0, 0), border, cfg.player, 32);
                        }
                    }
                }
            };

            drawPlayer(m_player1);
            if (m_gameState.m_isDualMode) drawPlayer(m_player2);
        }
    };

    #define $hitbox static_cast<ShowHitboxesGJBGLHook*>(static_cast<GJBaseGameLayer*>(this))

    class $modify(ShowHitboxesPLHook, PlayLayer) {
        void createObjectsFromSetupFinished() {
            PlayLayer::createObjectsFromSetupFinished();
            $hitbox->createDrawNode();
        }

        void updateVisibility(float dt) override {
            PlayLayer::updateVisibility(dt);
            $hitbox->visitHitboxes();
        }

        void resetLevel() override {
            PlayLayer::resetLevel();
            $hitbox->resetTrail();
        }
    };

    class $modify(ShowHitboxesLELHook, LevelEditorLayer) {
        bool init(GJGameLevel* level, bool unk) {
            if (!LevelEditorLayer::init(level, unk)) return false;
            $hitbox->createDrawNode();
            return true;
        }

        void updateVisibility(float dt) override {
            LevelEditorLayer::updateVisibility(dt);
            $hitbox->visitHitboxes();
        }
    };
}
