//----------------------------------------------------------------------------
//! @file   OptionsScene.cpp
//! @brief  設定の画面の実装
//! @note   変えた値はすぐに効かせて保存する（言語は画面を作り直す）
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>
#include <Scenes/OptionsScene.hpp>

#include <Game/Localization.hpp>
#include <Game/Music.hpp>
#include <Game/Options.hpp>
#include <Scenes/TitleScene.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <memory>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;
    using UI::TextStyle;

    namespace {
        const hlslpp::float2 kPaper(250.0f, 64.0f);
        constexpr float      kLabelX   = 72.0f;     // 項目名の左端（紙の中）
        constexpr float      kControlX = 268.0f;    // 部品の左端（紙の中）
        constexpr float      kRowTop   = 124.0f;
        constexpr float      kRowStep  = 62.0f;
    }    // namespace

    void OptionsScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        UI::AddUIMotionSystems(m_scene);
        Fx::SetupUI(m_scene);
        auto camera = CreateTableSet(m_scene);
        FrameRegion(m_scene.GetRegistry().GetComponent<CameraRigComponent>(camera), hlslpp::float2(0.0f, 0.0f), hlslpp::float2(4.0f, 3.0f), 1.0f, 1.0f);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        UI::Vignette(m_scene, 1);
        PlayMusic(GetEngineContext(m_scene), MusicMood::Title);

        const Options& o     = CurrentOptions();
        auto           paper = UI::Image(m_scene, UI::Images::kPanelOptions, kPaper, 10);
        Fx::AddGlint(m_scene, paper, 17);
        UI::Label(m_scene, Text("options.title"), hlslpp::float2(kLabelX - 6, 46), TextStyle::Heading, paper, 30, 0.0f, 0.86f);

        auto row = [&](int i, const char* key) {
            UI::Label(m_scene, Text(key), hlslpp::float2(kLabelX, kRowTop + kRowStep * i + 6), TextStyle::Heading, paper, 30, 200.0f, 0.5f);
            return hlslpp::float2(kControlX, kRowTop + kRowStep * i);
        };
        m_language.Create(m_scene, paper, row(0, "options.language"), {Text("options.lang.ja"), Text("options.lang.en")},
                          LanguageFromCode(o.language) == Language::English ? 1 : 0, 1);
        m_master.Create(m_scene, paper, row(1, "options.master") + hlslpp::float2(14, 26), 300.0f, o.master);
        m_bgm.Create(m_scene, paper, row(2, "options.bgm") + hlslpp::float2(14, 26), 300.0f, o.bgm);
        m_effects.Create(m_scene, paper, row(3, "options.effects"), {Text("options.effects.0"), Text("options.effects.1"), Text("options.effects.2")},
                         o.effects, 2);
        m_quality.Create(m_scene, paper, row(4, "options.quality"),
                         {Text("options.quality.0"), Text("options.quality.1"), Text("options.quality.2"), Text("options.quality.3")}, o.quality, 3);
        m_drift.Create(m_scene, paper, row(5, "options.drift"), {Text("options.on"), Text("options.off")}, o.cameraDrift ? 0 : 1, 4);
        UI::Label(m_scene, Text("options.footer"), hlslpp::float2(kLabelX + 4, 500), TextStyle::Whisper, paper, 30, 0.0f, 0.36f);

        m_back = UI::Image(m_scene, UI::NameTag(1), hlslpp::float2(1060, 598), 24, entt::null, true, 0.78f);
        UI::TagLabel(m_scene, m_back, UI::NameTag(1), 0.78f, Text("common.toTitle"), 0.42f, 34);
        UI::AddFloat(m_scene, m_back, 7, true, 2.0f);
        Tsukino::Core::Log::Info("OptionsScene: initialized");
    }

    void OptionsScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        auto&    context = GetEngineContext(m_scene);
        Options& o       = CurrentOptions();

        if(m_language.Update(m_scene)) {
            o.language = m_language.Selected() == 1 ? "en" : "ja";
            StoreOptions();
            ApplyOptions(context);
            api.ChangeScene(std::make_unique<OptionsScene>());    // 文字を今の言語で作り直す
            return;
        }
        bool released = false;
        if(m_master.Update(m_scene, released) || released) {
            o.master = m_master.Value();
            SetMusicVolume(context, o.master, o.bgm);
            if(released) {
                StoreOptions();
            }
        }
        if(m_bgm.Update(m_scene, released) || released) {
            o.bgm = m_bgm.Value();
            SetMusicVolume(context, o.master, o.bgm);
            if(released) {
                StoreOptions();
            }
        }
        if(m_effects.Update(m_scene)) {
            o.effects = m_effects.Selected();
            StoreOptions();
            ApplyOptions(context);
        }
        if(m_quality.Update(m_scene)) {
            o.quality = m_quality.Selected();
            StoreOptions();
            ApplyOptions(context);
        }
        if(m_drift.Update(m_scene)) {
            o.cameraDrift = m_drift.Selected() == 0;
            StoreOptions();
        }

        const auto* back = m_scene.GetRegistry().try_get<PointerTargetComponent>(m_back);
        if((back && back->clicked) || context.inputSystem->IsKeyPressed(Tsukino::Input::KeyCode::Escape)) {
            api.ChangeScene(std::make_unique<TitleScene>());
        }
    }

}    // namespace Tarot
