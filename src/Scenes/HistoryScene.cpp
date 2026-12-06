//----------------------------------------------------------------------------
//! @file   HistoryScene.cpp
//! @brief  占いの記録の実装
//! @note   ホイールで送る。短冊に触れると右の紙にその回の札が出て、押すと卓に並べて見返す
//----------------------------------------------------------------------------
#include <Scenes/HistoryScene.hpp>

#include <Scenes/ReadingScene.hpp>
#include <Scenes/TitleScene.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;
    using Tsukino::Input::KeyCode;
    using UI::TextStyle;

    namespace {
        constexpr size_t kVisible   = 5;         // 一度に見える短冊
        constexpr float  kSlipW     = 560.0f;
        constexpr float  kSlipH     = 108.0f;
        constexpr size_t kNone      = static_cast<size_t>(-1);
        constexpr int    kListLines = 9;         // 結果の紙に書く札の行数

        constexpr const char* kFooter = "左クリック　その日の札を見返す\nホイール　古い記録へ　　Esc　タイトルへ";

        std::string CardShort(const DrawnCard& card) {
            return std::string(AllCards()[card.index].nameJa) + (card.reversed ? "（逆）" : "（正）");
        }

        bool Hovered(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity e) {
            const auto* p = e == entt::null ? nullptr : registry.try_get<PointerTargetComponent>(e);
            return p && p->hovered;
        }

        bool Clicked(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity e) {
            const auto* p = e == entt::null ? nullptr : registry.try_get<PointerTargetComponent>(e);
            return p && p->clicked;
        }
    }    // namespace

    void HistoryScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        UI::AddUIMotionSystems(m_scene);
        auto camera = CreateTableSet(m_scene);
        FrameRegion(m_scene.GetRegistry().GetComponent<CameraRigComponent>(camera), hlslpp::float2(0.0f, 0.0f), hlslpp::float2(4.0f, 3.0f), 1.0f, 1.0f);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        UI::Vignette(m_scene, 1);

        m_entries = LoadHistory();
        std::reverse(m_entries.begin(), m_entries.end());

        UI::Label(m_scene, "占いの記録", hlslpp::float2(64, 34), TextStyle::Title, entt::null, 16, 0.0f, 0.8f);
        UI::Label(m_scene, std::to_string(m_entries.size()) + " 件", hlslpp::float2(300, 58), TextStyle::Title, entt::null, 16, 0.0f, 0.4f);

        m_panel.Create(m_scene, "占いの記録", kFooter);
        if(m_entries.empty()) {
            m_panel.ShowIntro(m_scene, "まだ記録はありません", "占いで札を全部めくると、ここに残ります。今日の一枚は一日に一度だけ残ります。");
        } else {
            m_panel.ShowIntro(m_scene, "あの日の札", "短冊に触れると、その日に出た札がここに並びます。押すと卓に並べて見返せます。");
        }

        m_back = UI::Image(m_scene, UI::NameTag(1), hlslpp::float2(846, 600), 24, entt::null, true, 0.78f);
        UI::TagLabel(m_scene, m_back, UI::NameTag(1), 0.78f, "タイトルへ", 0.42f, 34);
        UI::AddFloat(m_scene, m_back, 7, true, 2.0f);

        Rebuild();
        Tsukino::Core::Log::Info("HistoryScene: " + std::to_string(m_entries.size()) + " entries");
    }

    void HistoryScene::Rebuild() {
        for(auto e : m_parts) {
            m_scene.DestroyEntity(e);
        }
        m_parts.clear();
        m_slips.clear();
        m_hovered = kNone;

        auto& registry = m_scene.GetRegistry();
        for(size_t k = 0; k < kVisible && m_first + k < m_entries.size(); ++k) {
            const auto&  entry  = m_entries[m_first + k];
            const auto&  spread = GetSpread(entry.spread);
            const float  jitter = 14.0f * std::sin((m_first + k) * 2.9f);
            auto         slip   = UI::Image(m_scene, UI::Images::kPanelSmall, hlslpp::float2(58.0f + jitter, 112.0f + k * (kSlipH + 8.0f)), 12, entt::null, true);
            registry.GetComponent<UIRectComponent>(slip).size = hlslpp::float2(kSlipW, kSlipH + 26.0f);

            std::string cards;
            for(size_t i = 0; i < entry.cards.size() && i < 3; ++i) {
                cards += (i ? "・" : "") + CardShort(entry.cards[i]);
            }
            if(entry.cards.size() > 3) {
                cards += "　ほか" + std::to_string(entry.cards.size() - 3) + "枚";
            }
            m_parts.push_back(slip);
            m_parts.push_back(UI::Label(m_scene, entry.time, hlslpp::float2(110, 30), TextStyle::Whisper, slip, 20, 0.0f, 0.34f));
            m_parts.push_back(UI::Label(m_scene, entry.daily ? std::string("今日の一枚") : std::string(spread.name), hlslpp::float2(66, 52),
                                        TextStyle::Heading, slip, 20, 0.0f, 0.46f));
            auto list = UI::Label(m_scene, cards, hlslpp::float2(68, 88), TextStyle::Body, slip, 20, 0.0f, 0.36f);
            registry.GetComponent<FontComponent>(list).maxWidth = kSlipW - 150.0f;    // 一行に収まらなければ縮める
            m_parts.push_back(list);
            UI::AddFloat(m_scene, slip, 80 + static_cast<int>(m_first + k), true, 1.8f);
            UITweenUtility::FadeIn(registry, slip, 0.04f * k, 0.25f);
            m_slips.push_back(slip);
        }

        const size_t rest = m_entries.size() > m_first + kVisible ? m_entries.size() - m_first - kVisible : 0;
        if(rest > 0) {
            m_parts.push_back(UI::Label(m_scene, "ホイールでさらに古い記録（あと " + std::to_string(rest) + " 件）", hlslpp::float2(96, 700),
                                        TextStyle::Title, entt::null, 16, 0.0f, 0.34f));
        }
    }

    void HistoryScene::ShowSummary(size_t index) {
        const auto& entry  = m_entries[index];
        const auto& spread = GetSpread(entry.spread);
        std::string body;
        for(size_t i = 0; i < entry.cards.size(); ++i) {
            if(static_cast<int>(i) == kListLines) {
                body += "ほか " + std::to_string(entry.cards.size() - i) + " 枚";
                break;
            }
            body += std::string(spread.positions[i].name) + "　" + CardShort(entry.cards[i]) + "\n";
        }
        m_panel.SetKicker(m_scene, entry.time);
        m_panel.ShowIntro(m_scene, entry.daily ? std::string("今日の一枚") : std::string(spread.name), body);
    }

    void HistoryScene::OnUpdate(EngineAPI& api, float deltaTime) {
        auto& registry = m_scene.GetRegistry();
        auto& input    = *GetEngineContext(m_scene).inputSystem;

        // ホイールで送る
        const float wheel = input.GetWheelDelta();
        if(wheel != 0.0f && !m_entries.empty()) {
            const size_t last  = m_entries.size() > kVisible ? m_entries.size() - kVisible : 0;
            const size_t first = wheel < 0.0f ? std::min(m_first + 1, last) : (m_first > 0 ? m_first - 1 : 0);
            if(first != m_first) {
                m_first = first;
                Rebuild();
            }
        }

        m_scene.Update(deltaTime);

        for(size_t k = 0; k < m_slips.size(); ++k) {
            if(Hovered(registry, m_slips[k]) && m_hovered != m_first + k) {
                m_hovered = m_first + k;
                ShowSummary(m_hovered);
            }
            if(Clicked(registry, m_slips[k])) {
                ReadingOptions options;
                options.replay      = true;
                options.replayEntry = m_entries[m_first + k];
                api.ChangeScene(std::make_unique<ReadingScene>(options));
                return;
            }
        }
        if(Clicked(registry, m_back) || input.IsKeyPressed(KeyCode::Escape)) {
            api.ChangeScene(std::make_unique<TitleScene>());
        }
    }

}    // namespace Tarot
