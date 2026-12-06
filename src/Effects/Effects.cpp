//----------------------------------------------------------------------------
//! @file   Effects.cpp
//! @brief  演出の実装
//! @note   粒子は BurstEmitter（エンジン）で撒き、光はブルームで滲ませる。1 m = 1 単位なので粒子の大きさ・速さは m で指定する
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>

#include <Game/Options.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <UI/Ornate.hpp>

#include <Tsukino/BuiltIn/ECS/Component/AmbientParticleComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/BloomComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Particle/BurstEmitter.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Window.hpp>
#include <Tsukino/EngineIntegration/ECS/System/AmbientParticleSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/BloomSystem.hpp>
#include <Tsukino/EngineIntegration/ECS/System/BurstParticleSystem.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <random>
#include <vector>

namespace Tarot::Fx {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        //! 表の板を一瞬光らせる。
        struct CardGlowComponent {
            float          time   = 0.0f;
            float          length = 0.45f;
            hlslpp::float3 color  = hlslpp::float3(1.6f, 1.1f, 0.5f);
        };

        //! 大アルカナの光の柱（しばらく上向きの粒を出し続ける）。
        struct PillarComponent {
            hlslpp::float3 position;
            float          remaining = 1.0f;
            float          timer     = 0.0f;
            float          scale     = 1.0f;    // 粒の数の倍率（設定の強さ）
        };

        //! 蝋燭の灯り（点光源をゆらす）。
        struct CandleComponent {
            float          baseIntensity = 1.6f;
            hlslpp::float3 baseColor     = hlslpp::float3(1.0f, 0.62f, 0.3f);
            float          phase         = 0.0f;
            float          time          = 0.0f;
        };

        //! 奥に漂う光の玉（ゆっくり上下し、明るさがゆらぐ）。
        struct WispComponent {
            hlslpp::float3 base;
            float          phase = 0.0f;
            float          time  = 0.0f;
        };

        //! UI の光の帯。
        struct GlintComponent {
            Tsukino::ECS::Entity target   = entt::null;
            float                wait     = 3.0f;    // 次に流すまで（秒）
            float                progress = -1.0f;   // 流れている間 0〜1、待っている間は負
            float                interval = 8.0f;
            bool                 once     = false;
        };

        //! UI の弾ける粒。
        struct UISparkComponent {
            hlslpp::float2 velocity;
            float          age  = 0.0f;
            float          life = 0.5f;
        };

        bool& GlintHold() {
            static bool hold = false;
            return hold;
        }

        std::mt19937& Rng() {
            static std::mt19937 rng(std::random_device{}());
            return rng;
        }

        float Scale() {
            switch(CurrentEffects()) {
                case EffectsLevel::Subtle: return 0.5f;
                case EffectsLevel::Off: return 0.0f;
                default: return 1.0f;
            }
        }

        Tsukino::Asset::AssetHandle Texture(Tsukino::ECS::Scene& scene, const UI::ImageSpec& image) {
            return LoadAsset(scene, image.path);
        }

        //! 卓の演出のシステム（表の光・光の柱・蝋燭・光の玉）。
        class TableFxSystem : public Tsukino::ECS::ISystem {
        public:
            explicit TableFxSystem(Tsukino::ECS::Scene& scene)
                : m_scene(scene) {}

            void Update(Tsukino::ECS::Registry& registry, float dt) override {
                // 表の光：上げてから 0 へ戻す
                std::vector<Tsukino::ECS::Entity> done;
                for(auto e : registry.View<CardGlowComponent>()) {
                    auto& g = registry.GetComponent<CardGlowComponent>(e);
                    g.time += dt;
                    const float t    = std::clamp(g.time / g.length, 0.0f, 1.0f);
                    const float fade = t < 0.15f ? t / 0.15f : 1.0f - (t - 0.15f) / 0.85f;
                    auto*       block = registry.try_get<MaterialPropertyBlockComponent>(e);
                    if(!block) {
                        block = &registry.AddComponent<MaterialPropertyBlockComponent>(e);
                    }
                    block->emissive = g.color * (fade * fade);
                    if(t >= 1.0f) {
                        block->emissive.reset();
                        done.push_back(e);
                    }
                }
                for(auto e : done) {
                    registry.RemoveComponent<CardGlowComponent>(e);
                }

                // 光の柱：0.05 秒ごとに上向きの細い粒を撒く
                done.clear();
                for(auto e : registry.View<PillarComponent>()) {
                    auto& p = registry.GetComponent<PillarComponent>(e);
                    p.remaining -= dt;
                    p.timer -= dt;
                    while(p.timer <= 0.0f && p.remaining > 0.0f) {
                        p.timer += 0.05f;
                        BurstParams column;
                        column.count         = std::max(1, static_cast<int>(5 * p.scale));
                        column.speedMin      = 1.4f;
                        column.speedMax      = 2.6f;
                        column.upwardBias    = 1.0f;
                        column.spread        = 0.06f;
                        column.lifeMin       = 0.7f;
                        column.lifeMax       = 1.3f;
                        column.sizeMin       = 0.05f;
                        column.sizeMax       = 0.11f;
                        column.endSizeScale  = 0.3f;
                        column.gravity       = -0.8f;
                        column.drag          = 0.6f;
                        column.radius        = 0.22f;
                        column.colorA        = hlslpp::float4(3.2f, 2.6f, 4.2f, 1.0f);    // 白に近い淡い紫
                        column.colorB        = hlslpp::float4(4.0f, 3.0f, 1.4f, 1.0f);    // 金
                        column.texturePixels = UI::Images::kSpark.width;
                        BurstEmitter::Emit(m_scene, Texture(m_scene, UI::Images::kSpark), column, p.position, Rng());
                    }
                    if(p.remaining <= 0.0f) {
                        done.push_back(e);
                    }
                }
                for(auto e : done) {
                    m_scene.DestroyEntity(e);
                }

                // 蝋燭：周期のそろわない sin を重ねてゆらす
                for(auto e : registry.View<CandleComponent, PointLightComponent>()) {
                    auto& c = registry.GetComponent<CandleComponent>(e);
                    auto& l = registry.GetComponent<PointLightComponent>(e);
                    c.time += dt;
                    const float n = 0.55f * std::sin(c.time * 7.1f + c.phase) + 0.3f * std::sin(c.time * 13.7f + c.phase * 2.3f) +
                                    0.15f * std::sin(c.time * 23.3f + c.phase * 0.7f);
                    l.intensity = c.baseIntensity * (1.0f + 0.12f * n);
                    l.color     = c.baseColor + hlslpp::float3(0.0f, 0.03f * n, 0.02f * n);
                }

                // 光の玉：ゆっくり上下し、明るさがゆらぐ
                for(auto e : registry.View<WispComponent, TransformComponent>()) {
                    auto& w = registry.GetComponent<WispComponent>(e);
                    auto& t = registry.GetComponent<TransformComponent>(e);
                    w.time += dt;
                    t.position = w.base + hlslpp::float3(0.06f * std::sin(w.time * 0.31f + w.phase), 0.08f * std::sin(w.time * 0.53f + w.phase),
                                                         0.05f * std::sin(w.time * 0.27f));
                    t.dirty = true;
                    if(auto* block = registry.try_get<MaterialPropertyBlockComponent>(e)) {
                        const float glow = 2.4f + 0.5f * std::sin(w.time * 5.3f + w.phase) + 0.3f * std::sin(w.time * 11.0f);
                        block->emissive  = hlslpp::float3(1.0f, 0.6f, 0.28f) * glow;
                    }
                }
            }

        private:
            Tsukino::ECS::Scene& m_scene;
        };

        //! UI の演出のシステム（光の帯・弾ける粒）。
        class UIFxSystem : public Tsukino::ECS::ISystem {
        public:
            explicit UIFxSystem(Tsukino::ECS::Scene& scene)
                : m_scene(scene) {}

            void Update(Tsukino::ECS::Registry& registry, float dt) override {
                const bool enabled = CurrentEffects() != EffectsLevel::Off;
                std::vector<Tsukino::ECS::Entity> done;
                for(auto e : registry.View<GlintComponent, TransformComponent, SpriteComponent>()) {
                    auto& g = registry.GetComponent<GlintComponent>(e);
                    auto& s = registry.GetComponent<SpriteComponent>(e);
                    auto& t = registry.GetComponent<TransformComponent>(e);
                    if(!registry.IsValid(g.target)) {
                        done.push_back(e);
                        continue;
                    }
                    const auto& rect  = registry.GetComponent<UIRectComponent>(g.target);
                    const auto& band  = registry.GetComponent<UIRectComponent>(e);
                    if(g.progress < 0.0f) {
                        g.wait -= dt;
                        s.tintColor.w = 0.0f;
                        if((g.wait <= 0.0f || GlintHold()) && enabled) {
                            g.progress = 0.0f;
                        }
                        continue;
                    }
                    g.progress += dt / 0.9f;
                    if(GlintHold()) {
                        g.progress = 0.5f;    // 撮影用：帯を真ん中で止めて、いちばん明るいまま
                    }
                    // 左外から右外へ、斜めの帯を流す
                    const float x = -float(band.size.x) + (float(rect.size.x) + float(band.size.x)) * g.progress;
                    t.position    = hlslpp::float3(x, (float(rect.size.y) - float(band.size.y)) * 0.5f, 0.0f);
                    t.dirty       = true;
                    s.tintColor.w = 0.5f * std::sin(std::clamp(g.progress, 0.0f, 1.0f) * 3.1415926f);
                    if(g.progress >= 1.0f) {
                        if(g.once) {
                            done.push_back(e);
                            continue;
                        }
                        g.progress = -1.0f;
                        g.wait     = g.interval * (0.7f + 0.6f * std::uniform_real_distribution<float>(0.0f, 1.0f)(Rng()));
                    }
                }
                for(auto e : registry.View<UISparkComponent, TransformComponent, SpriteComponent>()) {
                    auto& p = registry.GetComponent<UISparkComponent>(e);
                    auto& t = registry.GetComponent<TransformComponent>(e);
                    p.age += dt;
                    p.velocity = p.velocity * std::exp(-2.5f * dt) + hlslpp::float2(0.0f, 260.0f * dt);
                    t.position += hlslpp::float3(float(p.velocity.x) * dt, float(p.velocity.y) * dt, 0.0f);
                    t.dirty                                            = true;
                    registry.GetComponent<SpriteComponent>(e).tintColor.w = std::max(0.0f, 1.0f - p.age / p.life);
                    if(p.age >= p.life) {
                        done.push_back(e);
                    }
                }
                for(auto e : done) {
                    m_scene.DestroyEntity(e);
                }
            }

        private:
            Tsukino::ECS::Scene& m_scene;
        };
    }    // namespace

    void SetupTable(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera) {
        auto& registry = scene.GetRegistry();
        scene.AddSystem(std::make_shared<BurstParticleSystem>(), -1);
        scene.AddSystem(std::make_shared<TableFxSystem>(scene), -1);
        scene.AddSystem(std::make_shared<AmbientParticleSystem>(), 12);
        scene.AddSystem(std::make_shared<BloomSystem>(), 15);

        const float scale = Scale();
        if(scale > 0.0f) {
            // 光った所（1.0 を超えた所）だけ滲ませる
            auto& bloom     = registry.AddComponent<BloomComponent>(camera);
            bloom.threshold = 1.0f;
            bloom.intensity = 0.55f;
            bloom.radius    = 1.1f;
            bloom.tint      = hlslpp::float3(1.0f, 0.86f, 0.7f);

            // ゆっくり漂う火の粉と埃（暖色・少なめ）
            auto  dust           = scene.CreateEntity();
            auto& a              = registry.AddComponent<AmbientParticleComponent>(dust);
            a.count              = static_cast<unsigned int>(220 * scale);
            a.volumeSize         = hlslpp::float3(9.0f, 3.0f, 9.0f);
            a.color              = hlslpp::float3(1.0f, 0.58f, 0.28f);
            a.intensity          = 0.9f;
            a.minSize            = 0.005f;
            a.maxSize            = 0.016f;
            a.minBrightness      = 0.2f;
            a.maxBrightness      = 2.2f;
            a.twinkle            = 0.7f;
            a.driftVelocity      = hlslpp::float3(0.02f, 0.05f, 0.01f);
            a.swayAmplitude      = 0.12f;
            a.swayFrequency      = 0.5f;

            // 奥に漂う光の玉（ブルームで滲む小さな球）
            const hlslpp::float3 wisps[] = {hlslpp::float3(-2.6f, 0.55f, 3.2f), hlslpp::float3(2.9f, 0.75f, 3.8f)};
            int                  i       = 0;
            for(const auto& p : wisps) {
                auto  orb   = CreatePrimitive(scene, PrimitiveShape::Sphere, p, hlslpp::float3(0.045f, 0.045f, 0.045f));
                auto& block = registry.AddComponent<MaterialPropertyBlockComponent>(orb);
                block.baseColor = hlslpp::float4(1.0f, 0.7f, 0.4f, 1.0f);
                block.emissive  = hlslpp::float3(2.4f, 1.4f, 0.6f);
                auto& w         = registry.AddComponent<WispComponent>(orb);
                w.base          = p;
                w.phase         = 1.7f * i++;
            }
        }

        // 蝋燭の点光源（卓の奥と左右の画面外）。演出を切っても灯りは残し、ゆらぎだけ止めない
        const hlslpp::float3 candles[] = {hlslpp::float3(-3.2f, 1.0f, 1.8f), hlslpp::float3(3.4f, 1.1f, 2.4f), hlslpp::float3(0.3f, 1.2f, 4.2f)};
        int                  k         = 0;
        for(const auto& p : candles) {
            auto  light       = scene.CreateEntity();
            auto& t           = registry.AddComponent<TransformComponent>(light);
            t.position        = p;
            t.dirty           = true;
            auto& l           = registry.AddComponent<PointLightComponent>(light);
            l.range           = 7.0f;
            l.intensity       = 1.6f;
            l.color           = hlslpp::float3(1.0f, 0.62f, 0.3f);
            auto& c           = registry.AddComponent<CandleComponent>(light);
            c.phase           = 2.1f * k++;
        }
    }

    void SetupUI(Tsukino::ECS::Scene& scene) {
        scene.AddSystem(std::make_shared<UIFxSystem>(scene), -2);
    }

    void CardRevealed(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity card, const hlslpp::float3& position, bool major, Tsukino::ECS::Entity camera) {
        const float scale = Scale();
        if(scale <= 0.0f) {
            return;
        }
        auto& registry = scene.GetRegistry();

        // 札の縁から金の火花
        BurstParams sparks;
        sparks.count         = static_cast<int>((major ? 70 : 32) * scale);
        sparks.speedMin      = 0.5f;
        sparks.speedMax      = major ? 2.2f : 1.5f;
        sparks.upwardBias    = 0.7f;
        sparks.spread        = 1.0f;
        sparks.lifeMin       = 0.45f;
        sparks.lifeMax       = 1.0f;
        sparks.sizeMin       = 0.035f;
        sparks.sizeMax       = 0.08f;
        sparks.endSizeScale  = 0.2f;
        sparks.gravity       = 1.4f;
        sparks.drag          = 2.4f;
        sparks.radius        = 0.32f;
        sparks.colorA        = hlslpp::float4(4.0f, 2.6f, 1.0f, 1.0f);
        sparks.colorB        = hlslpp::float4(3.0f, 1.7f, 0.6f, 1.0f);
        sparks.texturePixels = UI::Images::kSpark.width;
        BurstEmitter::Emit(scene, Texture(scene, UI::Images::kSpark), sparks, position + hlslpp::float3(0.0f, 0.05f, 0.0f), Rng());

        // 表をふわっと光らせる
        if(const auto* state = registry.try_get<TableCardComponent>(card); state && registry.IsValid(state->face)) {
            auto* existing = registry.try_get<CardGlowComponent>(state->face);
            auto& glow     = existing ? *existing : registry.AddComponent<CardGlowComponent>(state->face);
            glow           = CardGlowComponent{};
            glow.color  = major ? hlslpp::float3(2.2f, 1.7f, 1.1f) : hlslpp::float3(1.4f, 1.0f, 0.5f);
            glow.length = major ? 0.9f : 0.45f;
        }

        if(!major) {
            return;
        }
        // 大アルカナ：光の柱・渦を巻いて昇る星屑・カメラが一瞬寄る
        auto  pillar = scene.CreateEntity();
        auto& p      = registry.AddComponent<PillarComponent>(pillar);
        p.position   = position;
        p.remaining  = scale >= 1.0f ? 1.1f : 0.5f;
        p.scale      = scale;

        BurstParams stars;
        stars.count         = static_cast<int>(40 * scale);
        stars.speedMin      = 0.3f;
        stars.speedMax      = 0.9f;
        stars.upwardBias    = 1.0f;
        stars.spread        = 0.6f;
        stars.lifeMin       = 1.2f;
        stars.lifeMax       = 2.2f;
        stars.sizeMin       = 0.03f;
        stars.sizeMax       = 0.07f;
        stars.endSizeScale  = 0.1f;
        stars.gravity       = -0.35f;
        stars.drag          = 0.4f;
        stars.radius        = 0.5f;
        stars.delayMax      = 0.6f;
        stars.colorA        = hlslpp::float4(2.6f, 2.2f, 3.6f, 1.0f);
        stars.colorB        = hlslpp::float4(3.4f, 2.6f, 1.2f, 1.0f);
        stars.texturePixels = UI::Images::kEmber.width;
        BurstEmitter::Emit(scene, Texture(scene, UI::Images::kEmber), stars, position, Rng());

        if(auto* rig = registry.try_get<CameraRigComponent>(camera)) {
            rig->zoomPunch = 0.07f * scale;
        }
    }

    void AddGlint(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity target, int seed, bool once) {
        auto&       registry = scene.GetRegistry();
        const auto& rect  = registry.GetComponent<UIRectComponent>(target);
        const float h     = float(rect.size.y) * 1.25f;
        const float scale = h / UI::Images::kGlint.height;
        auto        band  = UI::Image(scene, UI::Images::kGlint, hlslpp::float2(-1000, 0), 60, target, false, scale);
        auto&       s     = registry.GetComponent<SpriteComponent>(band);
        s.blendMode       = SpriteBlendMode::Additive;
        s.tintColor       = UI::Srgb(1.0f, 0.86f, 0.55f, 0.0f);
        s.maskSource      = target;    // 紙や札の絵の形の中だけに流す（透明な余白と外には乗らない）
        s.raycastTarget   = false;
        auto& g           = registry.AddComponent<GlintComponent>(band);
        g.target          = target;
        g.once            = once;
        g.interval        = 7.0f + 2.5f * std::sin(seed * 1.9f);
        g.wait            = once ? 0.0f : 2.0f + std::fmod(std::abs(seed * 1.37f), 5.0f);
    }

    void SetGlintHold(bool hold) {
        GlintHold() = hold;
    }

    void UIBurst(Tsukino::ECS::Scene& scene, const hlslpp::float2& uiPoint) {
        const float scale = Scale();
        if(scale <= 0.0f) {
            return;
        }
        auto&                                 registry = scene.GetRegistry();
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        const int                             count = static_cast<int>(14 * scale);
        for(int i = 0; i < count; ++i) {
            const float angle = unit(Rng()) * 6.2831853f;
            const float speed = 90.0f + 170.0f * unit(Rng());
            const float size  = 0.25f + 0.35f * unit(Rng());
            auto        e     = UI::Image(scene, UI::Images::kEmber, uiPoint - hlslpp::float2(32.0f, 32.0f) * size, 200, entt::null, false, size);
            auto&       s     = registry.GetComponent<SpriteComponent>(e);
            s.blendMode       = SpriteBlendMode::Additive;
            s.tintColor       = UI::Srgb(1.0f, 0.78f, 0.38f, 1.0f);
            auto& p           = registry.AddComponent<UISparkComponent>(e);
            p.velocity        = hlslpp::float2(std::cos(angle), std::sin(angle) - 0.6f) * speed;
            p.life            = 0.35f + 0.3f * unit(Rng());
        }
    }

    hlslpp::float2 MouseUI(Tsukino::ECS::Scene& scene) {
        auto& context = GetEngineContext(scene);
        int   x = 0, y = 0;
        context.inputSystem->GetMousePosition(&x, &y);
        return hlslpp::float2(x * 1280.0f / static_cast<float>(context.window->GetWidth()), y * 720.0f / static_cast<float>(context.window->GetHeight()));
    }

}    // namespace Tarot::Fx
