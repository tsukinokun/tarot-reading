//----------------------------------------------------------------------------
//! @file   UIMotion.cpp
//! @brief  常に動く UI の実装
//----------------------------------------------------------------------------
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>

#include <cmath>
#include <memory>

namespace Tarot::UI {

    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        constexpr float kTwoPi = 6.2831853f;

        //! UTF-8 の先頭から count 文字ぶんのバイト数を返します。
        size_t Utf8Bytes(const std::string& text, size_t count) {
            size_t i = 0;
            for(size_t n = 0; n < count && i < text.size(); ++n) {
                ++i;
                while(i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80) {
                    ++i;
                }
            }
            return i;
        }

        class UIFloatSystem : public Tsukino::ECS::ISystem {
        public:
            void Update(Tsukino::ECS::Registry& registry, float deltaTime) override {
                for(auto e : registry.View<TransformComponent, UIFloatComponent>()) {
                    auto& t = registry.GetComponent<TransformComponent>(e);
                    auto& f = registry.GetComponent<UIFloatComponent>(e);
                    f.time += deltaTime;

                    if(f.hoverable) {
                        const auto* pointer = registry.try_get<PointerTargetComponent>(e);
                        const float target  = (pointer && pointer->hovered) ? 1.0f : 0.0f;
                        f.lift += (target - f.lift) * (1.0f - std::exp(-12.0f * deltaTime));
                        if(auto* sprite = registry.try_get<SpriteComponent>(e)) {
                            const float light = f.dim + (1.0f - f.dim) * f.lift;
                            sprite->tintColor = hlslpp::float4(light, light, light, float(sprite->tintColor.w));
                        }
                    }

                    const float w = kTwoPi / f.period;
                    const float y = std::sin(f.time * w + f.phase) * f.amplitude - f.lift * f.hoverLift;
                    const float x = std::sin(f.time * w * 0.61f + f.phase * 1.7f) * f.sway;
                    t.position    = hlslpp::float3(float(f.base.x) + x, float(f.base.y) + y, float(t.position.z));
                    t.dirty       = true;
                }
            }
        };

        class TypewriterSystem : public Tsukino::ECS::ISystem {
        public:
            void Update(Tsukino::ECS::Registry& registry, float deltaTime) override {
                for(auto e : registry.View<FontComponent, TypewriterComponent>()) {
                    auto& w = registry.GetComponent<TypewriterComponent>(e);
                    w.time += deltaTime;
                    const size_t count = w.time <= 0.0f ? 0 : static_cast<size_t>(w.time * w.speed);
                    if(count == w.shown) {
                        continue;
                    }
                    w.shown = count;
                    registry.GetComponent<FontComponent>(e).text = w.full.substr(0, Utf8Bytes(w.full, count));
                }
            }
        };
    }    // namespace

    void AddFloat(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, int seed, bool hoverable, float amplitude) {
        auto& registry = scene.GetRegistry();
        auto& t        = registry.GetComponent<TransformComponent>(entity);
        auto& f        = registry.AddComponent<UIFloatComponent>(entity);
        // 種から周期と位相をばらつかせる（同じ種なら毎回同じ動き）
        const float r1 = std::fmod(std::abs(std::sin(seed * 12.9898f + 1.0f) * 43758.5453f), 1.0f);
        const float r2 = std::fmod(std::abs(std::sin(seed * 78.233f + 2.0f) * 24634.6345f), 1.0f);
        f.base         = hlslpp::float2(float(t.position.x), float(t.position.y));
        f.amplitude    = amplitude * (0.75f + 0.5f * r1);
        f.sway         = 0.6f + 0.9f * r2;
        f.period       = 4.2f + 2.6f * r2;
        f.phase        = r1 * kTwoPi;
        f.hoverable    = hoverable;
    }

    void SetFloatBase(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const hlslpp::float2& base) {
        if(auto* f = scene.GetRegistry().try_get<UIFloatComponent>(entity)) {
            f->base = base;
        }
    }

    void Typewrite(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const std::string& text, float delay, float speed) {
        auto& registry = scene.GetRegistry();
        auto* w        = registry.try_get<TypewriterComponent>(entity);
        if(!w) {
            w = &registry.AddComponent<TypewriterComponent>(entity);
        }
        w->full  = text;
        w->speed = speed;
        w->time  = -delay;
        w->shown = static_cast<size_t>(-1);
    }

    void AddUIMotionSystems(Tsukino::ECS::Scene& scene) {
        // Interaction（-6）が hovered を書いた後、Transform（0）より前
        scene.AddSystem(std::make_shared<UIFloatSystem>(), -2);
        scene.AddSystem(std::make_shared<TypewriterSystem>(), -2);
    }

}    // namespace Tarot::UI
