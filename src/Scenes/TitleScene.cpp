//----------------------------------------------------------------------------
//! @file   TitleScene.cpp
//! @brief  最初の画面の実装
//! @note   左下に大きな札 3 枚、右下に「ほかの占い」の短冊 4 枚、右上に吊るした名札 3 枚（今日の一枚・図鑑・記録）。
//!         グリッドに揃えず、大きさ・傾き・高さを 1 つずつ変えて重ねる。
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>
#include <Scenes/OptionsScene.hpp>
#include <Game/Music.hpp>
#include <Game/Localization.hpp>
#include <Scenes/TitleScene.hpp>

#include <Motion/CardMotion.hpp>
#include <Scenes/GalleryScene.hpp>
#include <Scenes/HistoryScene.hpp>
#include <Scenes/ReadingScene.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <Tarot/CardData.hpp>
#include <Tarot/Spread.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <random>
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
        Fx::SetupUI(m_scene);
        CreateTable();
        PlayMusic(GetEngineContext(m_scene), MusicMood::Title);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        UI::Vignette(m_scene, 1);

        // タイトルの紙（左上）
        auto title = UI::Image(m_scene, UI::Images::kPanelTitle, hlslpp::float2(30, 18), 10, entt::null, true);    // 押せる扱いにして、下の札に当たりを通さない
        m_title    = title;
        UI::Label(m_scene, Text("title.name"), hlslpp::float2(62, 62), TextStyle::Heading, title, 12, 0.0f, 1.12f);
        m_subtitle = UI::Label(m_scene, Text("title.subtitle"), hlslpp::float2(90, 138), TextStyle::Whisper, title, 12, 0.0f, 0.5f);
        m_scene.GetRegistry().GetComponent<FontComponent>(m_subtitle).maxWidth = 400.0f;    // 引いた札の言葉を出すときも紙の枠の中に収める
        UI::AddFloat(m_scene, title, 1, false, 2.0f);

        CreateSpreadCharms();
        CreateOtherSpreads();
        CreateModeTags();
        if(AutoShuffle()) {
            Later(1.0f, [this] {
                Shuffle();
                Redraw(1.15f);
            });
        }
        Tsukino::Core::Log::Info("TitleScene: initialized");
    }

    void TitleScene::CreateTable() {
        m_camera = CreateTableSet(m_scene);
        auto& rig = m_scene.GetRegistry().GetComponent<CameraRigComponent>(m_camera);
        FrameRegion(rig, hlslpp::float2(0.4f, 0.4f), hlslpp::float2(4.6f, 3.2f), 1.0f, 1.0f);

        // 卓の上に、扇に広げた山札と表の札。UI に隠れない、タイトルの紙と右の名札の列の間に置く
        for(int i = 0; i < 5; ++i) {
            const float t = static_cast<float>(i);
            TableSlot   slot;
            slot.home = hlslpp::float3(0.56f + t * 0.15f, 0.002f * i, 1.27f + 0.03f * std::sin(t));
            slot.yaw  = -0.4f + t * 0.14f;
            slot.card = CreateTableCard(m_scene, i, false, slot.home, slot.yaw, false);
            m_fan.push_back(slot);
        }
        m_face.home = hlslpp::float3(1.76f, 0.012f, 1.12f);
        m_face.yaw  = 0.18f;
        m_face.card = CreateTableCard(m_scene, 17, false, m_face.home, m_face.yaw, true);    // 星
    }

    void TitleScene::Later(float seconds, std::function<void()> action) {
        m_later.emplace_back(seconds, std::move(action));
    }

    void TitleScene::UpdateTableCards(bool overUI) {
        auto&      registry = m_scene.GetRegistry();
        const auto picked   = overUI ? entt::null : PickTableCard(m_scene, m_camera);

        // 演出の間は目標を動かさない（集めた山や、伏せた札の位置を上書きしないため）
        if(m_busy <= 0.0f) {
            auto hover = [&](const TableSlot& slot) {
                auto& motion = registry.GetComponent<CardMotionComponent>(slot.card);
                if(motion.flying) {
                    return;
                }
                const bool hovered    = slot.card == picked;
                motion.targetPosition = slot.home + hlslpp::float3(0.0f, hovered ? 0.06f : 0.0f, 0.0f);
                motion.targetScale    = hovered ? 1.05f : 1.0f;
            };
            for(const auto& slot : m_fan) {
                hover(slot);
            }
            hover(m_face);
        }

        auto& input = *GetEngineContext(m_scene).inputSystem;
        if(picked == entt::null || m_busy > 0.0f || !input.IsKeyPressed(Tsukino::Input::KeyCode::LButton)) {
            return;
        }
        Fx::UIBurst(m_scene, Fx::MouseUI(m_scene));
        if(picked == m_face.card) {
            Redraw(0.0f);
        } else {
            Shuffle();
            Redraw(1.15f);    // 切り終えたら、表の札も引き直す
        }
    }

    void TitleScene::Shuffle() {
        auto&                registry = m_scene.GetRegistry();
        const hlslpp::float3 center(0.86f, 0.0f, 1.29f);
        for(size_t i = 0; i < m_fan.size(); ++i) {
            auto&       motion = registry.GetComponent<CardMotionComponent>(m_fan[i].card);
            const float k      = static_cast<float>(i);
            motion.targetPosition = center + hlslpp::float3(0.0f, 0.004f * k, 0.0f);
            motion.targetRotation = CardRotation(0.06f * (k - 2.0f), false, false);
            motion.targetScale    = 1.0f;
            StartFlight(motion, 0.04f * k, 0.3f, 0.12f);
        }
        // 集まった山を軽く揺らして切り、また扇に広げる
        Later(0.5f, [this] {
            for(const auto& slot : m_fan) {
                StartShake(m_scene.GetRegistry().GetComponent<CardMotionComponent>(slot.card), 0.02f, 0.3f);
            }
        });
        Later(0.82f, [this] {
            auto& reg = m_scene.GetRegistry();
            for(size_t i = 0; i < m_fan.size(); ++i) {
                auto& motion          = reg.GetComponent<CardMotionComponent>(m_fan[i].card);
                motion.targetPosition = m_fan[i].home;
                motion.targetRotation = CardRotation(m_fan[i].yaw, false, false);
                StartFlight(motion, 0.06f * static_cast<float>(i), 0.38f, 0.16f, 0.03f);
            }
        });
        m_busy = std::max(m_busy, 1.5f);
    }

    void TitleScene::Redraw(float delay) {
        // 伏せる
        Later(delay, [this] {
            auto& motion          = m_scene.GetRegistry().GetComponent<CardMotionComponent>(m_face.card);
            motion.targetPosition = m_face.home;
            motion.targetRotation = CardRotation(m_face.yaw, false, false);
            motion.targetScale    = 1.0f;
            StartFlight(motion, 0.0f, 0.3f, 0.18f);
        });
        // 伏せ切ったら、裏のまま別の札に替えて、表に返す（裏はどの札も同じ絵なので替えても見えない）
        Later(delay + 0.34f, [this] {
            static std::mt19937 rng(std::random_device{}());
            const int           current = m_scene.GetRegistry().GetComponent<TableCardComponent>(m_face.card).cardIndex;
            int                 next    = current;
            while(next == current) {
                next = std::uniform_int_distribution<int>(0, static_cast<int>(AllCards().size()) - 1)(rng);
            }
            UI::DestroyTree(m_scene, m_face.card);
            m_face.card           = CreateTableCard(m_scene, next, false, m_face.home, m_face.yaw, false);
            auto& motion          = m_scene.GetRegistry().GetComponent<CardMotionComponent>(m_face.card);
            motion.targetRotation = CardRotation(m_face.yaw, false, true);
            m_scene.GetRegistry().GetComponent<TableCardComponent>(m_face.card).faceUp = true;
            StartFlight(motion, 0.0f, 0.45f, 0.22f, 0.05f);
            Later(0.45f * 0.82f, [this, next] {
                Fx::CardRevealed(m_scene, m_face.card, m_face.home, AllCards()[next].arcana == Arcana::Major, m_camera);
                ShowOmen(next);
            });
        });
        m_busy = std::max(m_busy, delay + 1.0f);
    }

    void TitleScene::ShowOmen(int cardIndex) {
        // 新しい紙を出すと札や名札にかかるので、タイトルの紙の副題の行に一文字ずつささやく
        const auto& text = CardTextOf(cardIndex);
        UI::Typewrite(m_scene, m_subtitle, text.name + "　―　" + text.uprightKeywords, 0.0f, 28.0f);
        Fx::AddGlint(m_scene, m_title, cardIndex, true);

        // しばらくしたら元の副題に戻す（その前に引き直していれば、新しいささやきを残す）
        const int serial = ++m_omenSerial;
        Later(7.0f, [this, serial] {
            if(m_omenSerial == serial) {
                UI::Typewrite(m_scene, m_subtitle, Text("title.subtitle"), 0.0f, 36.0f);
            }
        });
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
            auto name = UI::Label(m_scene, SpreadName(c.spread), hlslpp::float2(c.image.width * 0.5f, c.labelY), TextStyle::Heading, e, 20, 0.0f, 0.5f,
                      HorizontalAlign::Center);
            m_scene.GetRegistry().GetComponent<FontComponent>(name).maxWidth = c.image.width * 0.6f;    // 英語の長い名前は縮めて収める
            UI::AddFloat(m_scene, e, seed++, true, 3.0f);
            m_entries.push_back({e, [id = c.spread] { return OpenSpread(id); }});
            Fx::AddGlint(m_scene, e, seed);
        }
    }

    void TitleScene::CreateOtherSpreads() {
        UI::Label(m_scene, Text("title.others"), hlslpp::float2(776, 392), TextStyle::Title, entt::null, 16, 0.0f, 0.56f);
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
            auto name = UI::Label(m_scene, SpreadName(s.spread), hlslpp::float2(s.image.width * 0.5f, s.image.height * 0.66f), TextStyle::Heading, e, 20,
                      0.0f, 0.4f, HorizontalAlign::Center);
            m_scene.GetRegistry().GetComponent<FontComponent>(name).maxWidth = s.image.width * 0.58f;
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
            // 右端に縦に吊るす（卓の札にかからないよう、列の左は x 1060 より右）
            {"title.daily", hlslpp::float2(1074, 4),
             [] {
                 ReadingOptions options;
                 options.daily = true;
                 return std::unique_ptr<GameSceneBase>(std::make_unique<ReadingScene>(options));
             }},
            {"title.gallery", hlslpp::float2(1092, 92), [] { return std::unique_ptr<GameSceneBase>(std::make_unique<GalleryScene>()); }},
            {"title.history", hlslpp::float2(1068, 180), [] { return std::unique_ptr<GameSceneBase>(std::make_unique<HistoryScene>()); }},
            {"title.options", hlslpp::float2(1090, 268), [] { return std::unique_ptr<GameSceneBase>(std::make_unique<OptionsScene>()); }},
        };
        int i = 0;
        for(const auto& t : tags) {
            const auto& image = UI::NameTag(i);
            auto        e     = UI::Image(m_scene, image, t.topLeft, 14, entt::null, true);
            UI::TagLabel(m_scene, e, image, 1.0f, Text(t.text), 0.5f, 20);
            UI::AddFloat(m_scene, e, 30 + i, true, 3.5f);
            m_entries.push_back({e, t.open});
            ++i;
        }
    }

    void TitleScene::OnUpdate(EngineAPI& api, float deltaTime) {
        // 待たせていた演出を進める（呼んだ中で Later を足しても壊れないよう、取り出してから呼ぶ）
        m_busy = std::max(0.0f, m_busy - deltaTime);
        std::vector<std::function<void()>> due;
        for(auto it = m_later.begin(); it != m_later.end();) {
            it->first -= deltaTime;
            if(it->first <= 0.0f) {
                due.push_back(std::move(it->second));
                it = m_later.erase(it);
            } else {
                ++it;
            }
        }
        for(auto& action : due) {
            action();
        }

        // UI の入口かタイトルの紙の上なら、下の札は押させない
        auto& reg    = m_scene.GetRegistry();
        bool  overUI = reg.GetComponent<PointerTargetComponent>(m_title).hovered;
        for(const auto& entry : m_entries) {
            overUI = overUI || reg.GetComponent<PointerTargetComponent>(entry.entity).hovered;
        }
        if(!m_pending) {
            UpdateTableCards(overUI);
        }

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
                Fx::UIBurst(m_scene, Fx::MouseUI(m_scene));
                m_pending     = entry.open;
                m_pendingTime = kOpenDelay;
                return;
            }
        }
    }

}    // namespace Tarot
