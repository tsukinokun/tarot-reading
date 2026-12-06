//----------------------------------------------------------------------------
//! @file   ReadingScene.cpp
//! @brief  カードを配ってめくる画面の実装
//! @note   いまはスリーカード固定。クリックでめくる、R で配り直す、Esc でタイトルへ
//----------------------------------------------------------------------------
#include <Scenes/ReadingScene.hpp>

#include <Motion/CardMotion.hpp>
#include <Scenes/TitleScene.hpp>
#include <Table/TableCard.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/ModelComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <array>
#include <cmath>
#include <memory>
#include <string>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        const hlslpp::float3 kPilePosition(2.05f, 0.0f, 1.25f);    // 山札の位置（卓の右奥）
        constexpr float      kPileYaw       = 0.21f;
        constexpr int        kPileThickness = 9;          // 山札の見た目の枚数
        constexpr float      kPileStep      = 0.007f;     // 1 枚ぶんの厚み（m）

        // スリーカードの置き場所。わずかにずらして手で置いたように見せる
        struct Slot {
            const char*    name;
            hlslpp::float3 position;
            float          yaw;
        };
        const std::array<Slot, 3> kThreeCard = {{
            {"過去", hlslpp::float3(-0.86f, 0.0f, 0.22f), -0.05f},
            {"現在", hlslpp::float3(0.02f, 0.0f, 0.30f), 0.02f},
            {"未来", hlslpp::float3(0.88f, 0.0f, 0.19f), 0.07f},
        }};

        constexpr float kDealInterval = 0.28f;    // 1 枚ずつ配る間隔（秒）
        constexpr float kHoverLift    = 0.09f;    // カーソルが重なったときに浮かせる高さ（m）

        hlslpp::float4 Srgb(float r, float g, float b) {
            return hlslpp::float4(std::pow(r, 2.2f), std::pow(g, 2.2f), std::pow(b, 2.2f), 1.0f);
        }
    }    // namespace

    ReadingScene::ReadingScene(bool autoFlip)
        : m_deck(MakeSeed())
        , m_autoFlip(autoFlip) {}

    void ReadingScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        m_scene.AddSystem(std::make_shared<CardMotionSystem>(), -1);    // Transform（0）より前

        m_camera = CreateTableSet(m_scene);

        // 山札の見た目（裏向きの板を少しずつずらして重ねる）
        for(int i = 0; i < kPileThickness; ++i) {
            const hlslpp::float3 position = kPilePosition + hlslpp::float3(0.004f * std::sin(i * 2.3f), kPileStep * (i + 1), 0.004f * std::cos(i * 1.7f));
            auto                 e = CreatePrimitive(m_scene, PrimitiveShape::Plane, position, hlslpp::float3(kCardWidth, 1.0f, kCardHeight));
            m_scene.GetRegistry().GetComponent<ModelComponent>(e).materials.assign(1, Tsukino::Asset::AssetRef(LoadAsset(m_scene, kBackMaterialPath)));
            auto& t    = m_scene.GetRegistry().GetComponent<TransformComponent>(e);
            t.rotation = hlslpp::quaternion::rotation_y(kPileYaw + 0.02f * std::sin(i * 3.1f));
            m_pile.push_back(e);
        }

        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        m_nameText = CreateUIText(m_scene, "", hlslpp::float2(84, 560), Srgb(0.93f, 0.82f, 0.58f), entt::null, 12, hlslpp::float2(0, 0), 0.9f);
        m_bodyText = CreateUIText(m_scene, "札に触れて、めくってください", hlslpp::float2(92, 620), Srgb(0.82f, 0.72f, 0.56f), entt::null, 12,
                                  hlslpp::float2(0, 0), 0.6f);

        CreateUIText(m_scene, "クリック：札をめくる　　R：配り直す　　Esc：タイトルへ", hlslpp::float2(40, 28), Srgb(0.78f, 0.68f, 0.52f),
                     entt::null, 12, hlslpp::float2(0, 0), 0.5f);

        GetEngineContext(m_scene).renderer->SetClearColor(0.05f, 0.04f, 0.08f, 1.0f);
        Deal();
        Tsukino::Core::Log::Info("ReadingScene: initialized");
    }

    void ReadingScene::Deal() {
        // 山札の一番上から、1 枚ずつ間を置いて放物線で飛ばす
        const hlslpp::float3 top = kPilePosition + hlslpp::float3(0.0f, kPileStep * (kPileThickness + 1), 0.0f);
        for(size_t i = 0; i < kThreeCard.size(); ++i) {
            const DrawnCard drawn = m_deck.Draw();
            auto  card   = CreateTableCard(m_scene, drawn.index, drawn.reversed, top + hlslpp::float3(0.0f, 0.01f * i, 0.0f), kPileYaw, false);
            auto& motion = m_scene.GetRegistry().GetComponent<CardMotionComponent>(card);
            motion.targetPosition = kThreeCard[i].position + hlslpp::float3(0.0f, 0.004f * i, 0.0f);
            motion.targetRotation = CardRotation(kThreeCard[i].yaw, drawn.reversed, false);
            m_scene.GetRegistry().GetComponent<TableCardComponent>(card).yaw = kThreeCard[i].yaw;
            StartFlight(motion, 0.35f + kDealInterval * i, 0.5f, 0.55f, 0.07f);
            m_cards.push_back(card);
            Tsukino::Core::Log::Info(std::string("deal: ") + kThreeCard[i].name + " = " + AllCards()[drawn.index].id + (drawn.reversed ? " (reversed)" : ""));
        }
    }

    void ReadingScene::Flip(Tsukino::ECS::Entity card) {
        auto& registry = m_scene.GetRegistry();
        auto& state    = registry.GetComponent<TableCardComponent>(card);
        auto& motion   = registry.GetComponent<CardMotionComponent>(card);
        if(state.faceUp) {
            StartPunch(motion, 0.04f);    // もうめくってある札は軽く弾むだけ
            return;
        }
        // 少し持ち上げてから、カードの縦の軸で返して置く
        state.faceUp          = true;
        motion.targetRotation = CardRotation(state.yaw, state.reversed, true);
        StartFlight(motion, 0.0f, 0.55f, 0.42f, 0.08f);
        ShowCardText(card);
    }

    void ReadingScene::ShowCardText(Tsukino::ECS::Entity card) {
        auto&       registry = m_scene.GetRegistry();
        const auto& state    = registry.GetComponent<TableCardComponent>(card);
        const auto& info     = AllCards()[state.cardIndex];
        std::string slot;
        for(size_t i = 0; i < m_cards.size(); ++i) {
            if(m_cards[i] == card) {
                slot = kThreeCard[i].name;
            }
        }
        registry.GetComponent<FontComponent>(m_nameText).text =
            slot + "　" + info.nameJa + (state.reversed ? "（逆位置）" : "（正位置）");
        registry.GetComponent<FontComponent>(m_bodyText).text = state.reversed
                                                                    ? std::string(info.reversedKeywords) + "\n" + info.reversedMessage
                                                                    : std::string(info.uprightKeywords) + "\n" + info.uprightMessage;
    }

    void ReadingScene::UpdateHover() {
        auto& registry = m_scene.GetRegistry();
        auto  picked   = PickTableCard(m_scene, m_camera);
        for(size_t i = 0; i < m_cards.size(); ++i) {
            auto& state  = registry.GetComponent<TableCardComponent>(m_cards[i]);
            auto& motion = registry.GetComponent<CardMotionComponent>(m_cards[i]);
            if(motion.flying) {
                continue;
            }
            // 浮かせるのは目標の高さだけ。実際の動きは CardMotionSystem の指数追従に任せる
            state.hovered         = (m_cards[i] == picked);
            motion.targetPosition = kThreeCard[i].position + hlslpp::float3(0.0f, (state.hovered ? kHoverLift : 0.0f) + 0.004f * i, 0.0f);
            motion.targetScale    = state.hovered ? 1.04f : 1.0f;
        }
        m_hovered = picked;
    }

    void ReadingScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_time += deltaTime;
        auto& input = *GetEngineContext(m_scene).inputSystem;

        UpdateHover();
        if(input.IsKeyPressed(Tsukino::Input::KeyCode::LButton) && m_hovered != entt::null) {
            Flip(m_hovered);
        }
        if(input.IsKeyPressed(Tsukino::Input::KeyCode::R)) {
            api.ChangeScene(std::make_unique<ReadingScene>(m_autoFlip));
            return;
        }
        if(input.IsKeyPressed(Tsukino::Input::KeyCode::Escape)) {
            api.ChangeScene(std::make_unique<TitleScene>());
            return;
        }

        // 撮影用: 配り終えたら 1 枚ずつ自動でめくる
        if(m_autoFlip) {
            const float start = 0.35f + kDealInterval * kThreeCard.size() + 0.9f;
            for(size_t i = 0; i < m_cards.size(); ++i) {
                const float at = start + 0.7f * i;
                if(m_time >= at && m_time - deltaTime < at) {
                    Flip(m_cards[i]);
                }
            }
        }

        m_scene.Update(deltaTime);
    }

}    // namespace Tarot
