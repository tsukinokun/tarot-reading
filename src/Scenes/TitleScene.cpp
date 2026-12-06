//----------------------------------------------------------------------------
//! @file   TitleScene.cpp
//! @brief  スプレッドを選ぶ最初の画面
//! @note   いまは素材の見え方を確かめる仮の中身。札のどれかをクリックすると占いの画面（スリーカード）へ進む
//----------------------------------------------------------------------------
#include <Scenes/TitleScene.hpp>

#include <Scenes/ReadingScene.hpp>

#include <Tsukino/BuiltIn/ECS/Component/DirectionalLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/ModelComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <cmath>
#include <memory>
#include <string>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        // sRGB（見た目の色）を linear へ
        hlslpp::float4 Srgb(float r, float g, float b, float a = 1.0f) {
            return hlslpp::float4(std::pow(r, 2.2f), std::pow(g, 2.2f), std::pow(b, 2.2f), a);
        }

        // テーブルに平らに置いた板（カード・卓）を作り、マテリアルを差し替える
        Tsukino::ECS::Entity CreateFlat(Tsukino::ECS::Scene& scene, const std::string& material, const hlslpp::float3& position,
                                        const hlslpp::float3& scale, float yaw) {
            auto  e = CreatePrimitive(scene, PrimitiveShape::Plane, position, scale);
            auto& r = scene.GetRegistry();
            r.GetComponent<ModelComponent>(e).materials.assign(1, Tsukino::Asset::AssetRef(LoadAsset(scene, material)));
            auto& t                                      = r.GetComponent<TransformComponent>(e);
            t.rotation                                   = hlslpp::quaternion::rotation_y(yaw);
            t.dirty                                      = true;
            return e;
        }

        // 事前生成した画像をそのままの大きさで画面に置く
        Tsukino::ECS::Entity CreateImage(Tsukino::ECS::Scene& scene, const std::string& path, const hlslpp::float2& topLeft,
                                         const hlslpp::float2& size, int sortOrder, bool clickable = false) {
            auto  e = CreateUIPanel(scene, topLeft, size, hlslpp::float4(1, 1, 1, 1), entt::null, sortOrder, clickable);
            scene.GetRegistry().GetComponent<SpriteComponent>(e).textureHandle = LoadAsset(scene, path);
            return e;
        }
    }    // namespace

    void TitleScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);

        // --- 3D: 卓とカード ---
        AddCamera(m_scene, hlslpp::float3(0.0f, 4.6f, -3.4f), hlslpp::float3(0.0f, 0.0f, 0.2f));
        auto  light = AddDirectionalLight(m_scene, hlslpp::float3(0.35f, -1.0f, 0.5f), 2.2f);
        auto& lc    = m_scene.GetRegistry().GetComponent<DirectionalLightComponent>(light);
        lc.color    = hlslpp::float3(1.0f, 0.78f, 0.52f);    // 蝋燭の琥珀色

        CreateFlat(m_scene, "Assets/Materials/Table.tmat", hlslpp::float3(0, 0, 0), hlslpp::float3(12, 1, 8), 0.0f);
        const hlslpp::float3 card(0.62f, 1.0f, 1.07f);
        CreateFlat(m_scene, "Assets/Materials/Cards/major17.tmat", hlslpp::float3(-0.9f, 0.01f, 0.3f), card, -0.06f);
        CreateFlat(m_scene, "Assets/Materials/Cards/swords13.tmat", hlslpp::float3(0.0f, 0.01f, 0.4f), card, 0.03f);
        CreateFlat(m_scene, "Assets/Materials/Cards/back.tmat", hlslpp::float3(0.95f, 0.01f, 0.25f), card, 0.09f);

        // --- 画面 UI ---
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        CreateImage(m_scene, "Assets/Textures/UI/panel_title.png", hlslpp::float2(36, 22), hlslpp::float2(554, 246), 10);
        CreateText(m_scene);
        m_charms[0] = CreateImage(m_scene, "Assets/Textures/UI/charm_oracle.png", hlslpp::float2(64, 372), hlslpp::float2(230, 334), 10, true);
        m_charms[1] = CreateImage(m_scene, "Assets/Textures/UI/charm_three.png", hlslpp::float2(262, 400), hlslpp::float2(268, 300), 11, true);
        m_charms[2] = CreateImage(m_scene, "Assets/Textures/UI/charm_celtic.png", hlslpp::float2(500, 356), hlslpp::float2(244, 346), 10, true);
        CreateImage(m_scene, "Assets/Textures/UI/name_tag_b.png", hlslpp::float2(980, 96), hlslpp::float2(200, 146), 10);
        CreateImage(m_scene, "Assets/Textures/UI/wax_seal.png", hlslpp::float2(1120, 590), hlslpp::float2(136, 136), 10);
        auto vignette = CreateImage(m_scene, "Assets/Textures/UI/vignette.png", hlslpp::float2(0, 0), hlslpp::float2(1280, 720), 50);
        m_scene.GetRegistry().GetComponent<SpriteComponent>(vignette).raycastTarget = false;

        // 墨紺の闇
        GetEngineContext(m_scene).renderer->SetClearColor(0.05f, 0.04f, 0.08f, 1.0f);
        Tsukino::Core::Log::Info("TitleScene: initialized");
    }

    void TitleScene::CreateText(Tsukino::ECS::Scene& scene) {
        const auto ink = Srgb(0.24f, 0.14f, 0.12f);
        CreateUIText(scene, "夜更けのタロット", hlslpp::float2(92, 92), ink, entt::null, 12, hlslpp::float2(0, 0), 1.3f);
        CreateUIText(scene, "どの札で占いますか", hlslpp::float2(118, 168), Srgb(0.36f, 0.24f, 0.18f), entt::null, 12, hlslpp::float2(0, 0), 0.62f);
        CreateUIText(scene, "ひとつの月", hlslpp::float2(64, 612), ink, entt::null, 12, hlslpp::float2(230, 40), 0.62f);
        CreateUIText(scene, "三つの星", hlslpp::float2(262, 610), ink, entt::null, 13, hlslpp::float2(268, 40), 0.62f);
        CreateUIText(scene, "ケルトの十字", hlslpp::float2(500, 628), ink, entt::null, 12, hlslpp::float2(244, 40), 0.62f);
        CreateUIText(scene, "現在", hlslpp::float2(990, 160), ink, entt::null, 12, hlslpp::float2(150, 60), 0.6f);
        CreateUIText(scene, "札をクリックすると占いが始まります（いまはどれもスリーカード）", hlslpp::float2(560, 690),
                     Srgb(0.80f, 0.70f, 0.55f), entt::null, 60, hlslpp::float2(0, 0), 0.5f);
    }

    void TitleScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);

        auto& registry = m_scene.GetRegistry();
        for(auto charm : m_charms) {
            const auto& pointer = registry.GetComponent<PointerTargetComponent>(charm);
            // 指している札だけ少し明るく
            const float light                                  = pointer.hovered ? 1.0f : 0.82f;
            registry.GetComponent<SpriteComponent>(charm).tintColor = hlslpp::float4(light, light, light, 1.0f);
            if(pointer.clicked) {
                api.ChangeScene(std::make_unique<ReadingScene>());
                return;
            }
        }
    }

}    // namespace Tarot
