//----------------------------------------------------------------------------
//! @file   GalleryScene.cpp
//! @brief  カード図鑑の実装
//! @note   78 枚を最初に作り、選んだ組の札だけを卓へ飛ばして並べる（ほかは卓の下の手元に待たせる）
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>
#include <Game/Music.hpp>
#include <Game/Localization.hpp>
#include <Scenes/GalleryScene.hpp>

#include <Motion/CardMotion.hpp>
#include <Scenes/TitleScene.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <cmath>
#include <memory>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;
    using Tsukino::Input::KeyCode;
    using UI::TextStyle;

    namespace {
        constexpr float kSpacingX = 0.8f;     // 札の横の間隔（m）
        constexpr float kSpacingZ = 1.28f;    // 札の縦の間隔（m）


        bool Hovered(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity e) {
            const auto* p = e == entt::null ? nullptr : registry.try_get<PointerTargetComponent>(e);
            return p && p->hovered;
        }

        bool Clicked(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity e) {
            const auto* p = e == entt::null ? nullptr : registry.try_get<PointerTargetComponent>(e);
            return p && p->clicked;
        }
    }    // namespace

    void GalleryScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        UI::AddUIMotionSystems(m_scene);
        Fx::SetupUI(m_scene);
        m_camera = CreateTableSet(m_scene);
        PlayMusic(GetEngineContext(m_scene), MusicMood::Quiet);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        UI::Vignette(m_scene, 1);

        // 78 枚を卓の下の手元に用意する
        const auto& cards = AllCards();
        for(int i = 0; i < kCardCount; ++i) {
            m_cards[i] = CreateTableCard(m_scene, i, false, hlslpp::float3(0.0f, -3.0f, -6.0f), 0.0f, true);
        }

        // 組の名札（上に吊るす）
        for(int i = 0; i < 5; ++i) {
            const auto& image = UI::NameTag(i);
            const float scale = 0.74f;
            m_tabs[i]         = UI::Image(m_scene, image, hlslpp::float2(18.0f + i * 146.0f, -18.0f + 9.0f * std::sin(i * 2.1f)), 14, entt::null,
                                          true, scale);
            UI::TagLabel(m_scene, m_tabs[i], image, scale, Text("gallery.tab." + std::to_string(i)), 0.4f, 20);
            UI::AddFloat(m_scene, m_tabs[i], 60 + i, true, 2.5f);
        }

        m_panel.Create(m_scene, Text("gallery.title"), Text("gallery.footer"));
        Fx::AddGlint(m_scene, m_panel.Root(), 11);
        m_back = UI::Image(m_scene, UI::NameTag(1), hlslpp::float2(846, 600), 24, entt::null, true, 0.78f);
        UI::TagLabel(m_scene, m_back, UI::NameTag(1), 0.78f, Text("common.toTitle"), 0.42f, 34);
        UI::AddFloat(m_scene, m_back, 7, true, 2.0f);

        (void)cards;
        ShowArcana(Arcana::Major);
        Tsukino::Core::Log::Info("GalleryScene: initialized");
    }

    hlslpp::float3 GalleryScene::HandPosition() {
        const auto& rig = m_scene.GetRegistry().GetComponent<CameraRigComponent>(m_camera);
        return hlslpp::float3(float(rig.targetFocus.x) - 0.4f, -2.0f, float(RigEye(rig.targetFocus, rig.targetDistance, rig.pitch).z) + 0.5f);
    }

    void GalleryScene::ShowArcana(Arcana arcana) {
        Unfocus();
        auto&       registry = m_scene.GetRegistry();
        const auto& cards    = AllCards();

        // いま並んでいる札を手元へ戻す
        const hlslpp::float3 oldHand = HandPosition();
        int                  out     = 0;
        for(int i = 0; i < kCardCount; ++i) {
            if(cards[i].arcana == m_arcana && registry.GetComponent<CardMotionComponent>(m_cards[i]).targetPosition.y > -1.0f) {
                auto& motion          = registry.GetComponent<CardMotionComponent>(m_cards[i]);
                motion.targetPosition = oldHand;
                StartFlight(motion, 0.015f * out++, 0.4f, 0.3f);
            }
        }

        // 新しい組の並べ方（大アルカナは 6 列、小アルカナは 7 列）
        m_arcana = arcana;
        std::vector<int> indices;
        for(int i = 0; i < kCardCount; ++i) {
            if(cards[i].arcana == arcana) {
                indices.push_back(i);
            }
        }
        const int columns = arcana == Arcana::Major ? 6 : 7;
        const int rows    = (static_cast<int>(indices.size()) + columns - 1) / columns;
        const hlslpp::float2 lo(-(columns - 1) * kSpacingX * 0.5f, -(rows - 1) * kSpacingZ * 0.5f);
        // 手前の列ほど透視で大きく広がって見え、画面の左にはみ出すので、少し広めの範囲として合わせる
        FrameCards(m_scene, m_camera, lo * 1.18f, -lo * 1.18f, 0.6f);

        const hlslpp::float3 hand = HandPosition();
        for(size_t n = 0; n < indices.size(); ++n) {
            const int   i   = indices[n];
            const int   col = static_cast<int>(n) % columns;
            const int   row = static_cast<int>(n) / columns;
            const float yaw = 0.035f * std::sin(i * 2.3f);
            m_home[i]       = hlslpp::float3(float(lo.x) + col * kSpacingX, 0.0f, -float(lo.y) - row * kSpacingZ);
            auto& motion    = registry.GetComponent<CardMotionComponent>(m_cards[i]);
            auto& state     = registry.GetComponent<TableCardComponent>(m_cards[i]);
            state.reversed  = false;
            state.yaw       = yaw;
            motion.position    = hand;    // 手元から配る
            motion.initialized = true;    // 最初のフレームで Transform の位置に上書きされないように
            motion.targetPosition = m_home[i];
            motion.targetRotation = CardRotation(yaw, false, true);
            StartFlight(motion, 0.25f + 0.035f * n, 0.5f, 0.35f, 0.05f);
        }

        // 選んだ組の名札だけ明るく
        for(int t = 0; t < 5; ++t) {
            auto& f = registry.GetComponent<UI::UIFloatComponent>(m_tabs[t]);
            f.dim   = (t == static_cast<int>(arcana)) ? 1.0f : 0.72f;
        }
        m_panel.ShowIntro(m_scene, Text("gallery.tab." + std::to_string(static_cast<int>(arcana))), Text("gallery.intro"));
    }

    void GalleryScene::Focus(int card) {
        Unfocus();
        auto&              registry = m_scene.GetRegistry();
        auto&              state    = registry.GetComponent<TableCardComponent>(m_cards[card]);
        auto&              motion   = registry.GetComponent<CardMotionComponent>(m_cards[card]);
        hlslpp::float3     position;
        hlslpp::quaternion rotation;
        FocusPose(m_scene, m_camera, state.reversed, position, rotation);
        motion.targetPosition = position;
        motion.targetRotation = rotation;
        motion.targetScale    = 1.0f;
        StartFlight(motion, 0.0f, 0.45f, 0.18f);
        m_focused = card;
        m_panel.ShowCard(m_scene, "", "", card, state.reversed);

        m_turn = UI::Image(m_scene, UI::Images::kWaxSeal, hlslpp::float2(1134, 586), 26, entt::null, true, 0.92f);
        UI::Label(m_scene, Text("gallery.turn"), hlslpp::float2(62, 50), TextStyle::Seal, m_turn, 36, 0.0f, 0.0f, HorizontalAlign::Center);
        UI::AddFloat(m_scene, m_turn, 9, true, 2.5f);
        UITweenUtility::FadeIn(registry, m_turn, 0.1f, 0.3f);
    }

    void GalleryScene::Unfocus() {
        if(m_focused < 0) {
            return;
        }
        auto& registry        = m_scene.GetRegistry();
        auto& state           = registry.GetComponent<TableCardComponent>(m_cards[m_focused]);
        auto& motion          = registry.GetComponent<CardMotionComponent>(m_cards[m_focused]);
        state.reversed        = false;
        motion.targetPosition = m_home[m_focused];
        motion.targetRotation = CardRotation(state.yaw, false, true);
        StartFlight(motion, 0.0f, 0.45f, 0.22f, 0.04f);
        m_focused = -1;
        if(m_turn != entt::null) {
            UI::DestroyTree(m_scene, m_turn);    // 子の「逆さに」の文字ごと消す
            m_turn = entt::null;
        }
    }

    void GalleryScene::ToggleReversed() {
        if(m_focused < 0) {
            return;
        }
        auto&              registry = m_scene.GetRegistry();
        auto&              state    = registry.GetComponent<TableCardComponent>(m_cards[m_focused]);
        auto&              motion   = registry.GetComponent<CardMotionComponent>(m_cards[m_focused]);
        hlslpp::float3     position;
        hlslpp::quaternion rotation;
        state.reversed = !state.reversed;
        FocusPose(m_scene, m_camera, state.reversed, position, rotation);
        motion.targetRotation = rotation;    // 回るのは指数追従に任せる
        StartPunch(motion, 0.05f);
        m_panel.ShowCard(m_scene, "", "", m_focused, state.reversed);
    }

    void GalleryScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_time += deltaTime;
        auto& registry = m_scene.GetRegistry();
        auto& input    = *GetEngineContext(m_scene).inputSystem;

        bool overUI = m_panel.IsHovered(m_scene) || Hovered(registry, m_back) || Hovered(registry, m_turn);
        for(auto tab : m_tabs) {
            overUI = overUI || Hovered(registry, tab);
        }
        auto picked = overUI ? entt::null : PickTableCard(m_scene, m_camera);

        // 並んでいる札のホバー
        for(int i = 0; i < kCardCount; ++i) {
            if(AllCards()[i].arcana != m_arcana || i == m_focused) {
                continue;
            }
            auto& motion = registry.GetComponent<CardMotionComponent>(m_cards[i]);
            if(motion.flying) {
                continue;
            }
            const bool hovered    = m_cards[i] == picked && m_focused < 0;
            motion.targetPosition = m_home[i] + hlslpp::float3(0.0f, hovered ? 0.07f : 0.0f, 0.0f);
            motion.targetScale    = hovered ? 1.06f : 1.0f;
        }

        if(input.IsKeyPressed(KeyCode::LButton) && !overUI) {
            if(m_focused >= 0) {
                Unfocus();
            } else if(picked != entt::null) {
                const int i = registry.GetComponent<TableCardComponent>(picked).cardIndex;
                if(!registry.GetComponent<CardMotionComponent>(picked).flying) {
                    Focus(i);
                }
            }
        }
        // 右クリック：手に取っていれば逆さにする。並んでいる札なら、逆さのまま手に取る
        if(input.IsKeyPressed(KeyCode::RButton)) {
            if(m_focused < 0 && picked != entt::null && !registry.GetComponent<CardMotionComponent>(picked).flying) {
                Focus(registry.GetComponent<TableCardComponent>(picked).cardIndex);
            }
            ToggleReversed();
        }
        if(m_autoFocus && m_time >= 2.6f && m_time - deltaTime < 2.6f) {
            Focus(0);
        }
        if(m_autoFocus && m_time >= 3.6f && m_time - deltaTime < 3.6f) {
            ToggleReversed();
        }

        m_scene.Update(deltaTime);

        for(int t = 0; t < 5; ++t) {
            if(Clicked(registry, m_tabs[t]) && static_cast<int>(m_arcana) != t) {
                UITweenUtility::Punch(registry, m_tabs[t], 0.12f, 0.3f);
                ShowArcana(static_cast<Arcana>(t));
            }
        }
        if(Clicked(registry, m_turn)) {
            ToggleReversed();
        }
        if(Clicked(registry, m_back) || input.IsKeyPressed(KeyCode::Escape)) {
            api.ChangeScene(std::make_unique<TitleScene>());
        }
    }

}    // namespace Tarot
