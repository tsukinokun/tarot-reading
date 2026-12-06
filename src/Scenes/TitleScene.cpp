//----------------------------------------------------------------------------
//! @file   TitleScene.cpp
//! @brief  最初の画面の実装
//! @note   左下に大きな札 3 枚、右下に「ほかの占い」の短冊 4 枚、右上に吊るした名札 3 枚（今日の一枚・図鑑・記録）。
//!         グリッドに揃えず、大きさ・傾き・高さを 1 つずつ変えて重ねる。
//----------------------------------------------------------------------------
#include <Scenes/TitleScene.hpp>

#include <Motion/CardMotion.hpp>
#include <Scenes/GalleryScene.hpp>
#include <Scenes/HistoryScene.hpp>
#include <Scenes/ReadingScene.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <Tarot/Spread.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <string>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;
    using UI::TextStyle;

    namespace {
        constexpr float kOpenDelay = 0.18f;    // 押してから画面が移るまで（弾みを見せる）

        std::unique_ptr<GameSceneBase> OpenSpread(SpreadId id) {
            ReadingOptions options;
            options.spread = id;
            return std::make_unique<ReadingScene>(options);
        }

    }    // namespace

    void TitleScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        UI::AddUIMotionSystems(m_scene);
        CreateTable();
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        UI::Vignette(m_scene, 1);

        // タイトルの紙（左上）
        auto title = UI::Image(m_scene, UI::Images::kPanelTitle, hlslpp::float2(30, 18), 10);
        UI::Label(m_scene, "夜更けのタロット", hlslpp::float2(62, 62), TextStyle::Heading, title, 12, 0.0f, 1.12f);
        UI::Label(m_scene, "灯りの下で、札に問いかける", hlslpp::float2(90, 138), TextStyle::Whisper, title, 12, 0.0f, 0.5f);
        UI::AddFloat(m_scene, title, 1, false, 2.0f);

        CreateSpreadCharms();
        CreateOtherSpreads();
        CreateModeTags();
        Tsukino::Core::Log::Info("TitleScene: initialized");
    }

    void TitleScene::CreateTable() {
        auto  camera = CreateTableSet(m_scene);
        auto& rig    = m_scene.GetRegistry().GetComponent<CameraRigComponent>(camera);
        FrameRegion(rig, hlslpp::float2(0.4f, 0.4f), hlslpp::float2(4.6f, 3.2f), 1.0f, 1.0f);

        // 卓の上に、扇に広げた山札と表の札を数枚（UI の隙間から見える）
        for(int i = 0; i < 5; ++i) {
            const float t = static_cast<float>(i);
            CreateTableCard(m_scene, i, false, hlslpp::float3(-0.45f + t * 0.19f, 0.002f * i, 1.25f + 0.03f * std::sin(t)), -0.45f + t * 0.16f, false);
        }
        CreateTableCard(m_scene, 17, false, hlslpp::float3(1.05f, 0.012f, 1.05f), 0.22f, true);    // 星
    }

    void TitleScene::CreateSpreadCharms() {
        struct Charm {
            const UI::ImageSpec& image;
            hlslpp::float2       topLeft;
            SpreadId             spread;
            float                labelY;    // 名前を置く高さ（画像の上端から）
        };
        const Charm charms[] = {
            {UI::Images::kCharmOracle, hlslpp::float2(48, 372), SpreadId::OneOracle, 252},
            {UI::Images::kCharmThree, hlslpp::float2(246, 402), SpreadId::ThreeCard, 214},
            {UI::Images::kCharmCeltic, hlslpp::float2(486, 356), SpreadId::CelticCross, 262},
        };
        int seed = 10;
        for(const auto& c : charms) {
            auto e = UI::Image(m_scene, c.image, c.topLeft, 12 + seed % 3, entt::null, true);
            UI::Label(m_scene, GetSpread(c.spread).name, hlslpp::float2(c.image.width * 0.5f, c.labelY), TextStyle::Heading, e, 20, 0.0f, 0.5f,
                      HorizontalAlign::Center);
            UI::AddFloat(m_scene, e, seed++, true, 3.0f);
            m_entries.push_back({e, [id = c.spread] { return OpenSpread(id); }});
        }
    }

    void TitleScene::CreateOtherSpreads() {
        UI::Label(m_scene, "ほかの占い", hlslpp::float2(776, 392), TextStyle::Title, entt::null, 16, 0.0f, 0.56f);
        struct Slip {
            const UI::ImageSpec& image;
            hlslpp::float2       topLeft;
            SpreadId             spread;
        };
        const Slip slips[] = {
            {UI::Images::kSlipTwoChoice, hlslpp::float2(752, 438), SpreadId::TwoChoice},
            {UI::Images::kSlipHexagram, hlslpp::float2(872, 462), SpreadId::Hexagram},
            {UI::Images::kSlipHorseshoe, hlslpp::float2(988, 430), SpreadId::Horseshoe},
            {UI::Images::kSlipHoroscope, hlslpp::float2(1084, 456), SpreadId::Horoscope},
        };
        int seed = 20;
        for(const auto& s : slips) {
            auto e = UI::Image(m_scene, s.image, s.topLeft, 12 + seed % 2, entt::null, true);
            UI::Label(m_scene, GetSpread(s.spread).name, hlslpp::float2(s.image.width * 0.5f, s.image.height * 0.66f), TextStyle::Heading, e, 20,
                      0.0f, 0.4f, HorizontalAlign::Center);
            UI::AddFloat(m_scene, e, seed++, true, 2.4f);
            m_entries.push_back({e, [id = s.spread] { return OpenSpread(id); }});
        }
    }

    void TitleScene::CreateModeTags() {
        struct Tag {
            const char*    text;
            hlslpp::float2 topLeft;
            SceneFactory   open;
        };
        const Tag tags[] = {
            {"今日の一枚", hlslpp::float2(676, 70),
             [] {
                 ReadingOptions options;
                 options.daily = true;
                 return std::unique_ptr<GameSceneBase>(std::make_unique<ReadingScene>(options));
             }},
            {"カード図鑑", hlslpp::float2(868, 36), [] { return std::unique_ptr<GameSceneBase>(std::make_unique<GalleryScene>()); }},
            {"占いの記録", hlslpp::float2(1056, 84), [] { return std::unique_ptr<GameSceneBase>(std::make_unique<HistoryScene>()); }},
        };
        int i = 0;
        for(const auto& t : tags) {
            const auto& image = UI::NameTag(i);
            auto        e     = UI::Image(m_scene, image, t.topLeft, 14, entt::null, true);
            UI::TagLabel(m_scene, e, image, 1.0f, t.text, 0.5f, 20);
            UI::AddFloat(m_scene, e, 30 + i, true, 3.5f);
            m_entries.push_back({e, t.open});
            ++i;
        }
    }

    void TitleScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);

        if(m_pending) {
            m_pendingTime -= deltaTime;
            if(m_pendingTime <= 0.0f) {
                api.ChangeScene(m_pending());
            }
            return;
        }
        auto& registry = m_scene.GetRegistry();
        for(const auto& entry : m_entries) {
            if(registry.GetComponent<PointerTargetComponent>(entry.entity).clicked) {
                UITweenUtility::Punch(registry, entry.entity, 0.12f, 0.3f);
                m_pending     = entry.open;
                m_pendingTime = kOpenDelay;
                return;
            }
        }
    }

}    // namespace Tarot
