//----------------------------------------------------------------------------
//! @file   ReadingScene.cpp
//! @brief  札を配ってめくり、意味を読む画面の実装
//! @note   左クリック: 伏せた札をめくる／表の札を手に取る（もう一度で戻す）。右クリック: 戻す。Esc: タイトルへ
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>
#include <Game/Music.hpp>
#include <Game/Localization.hpp>
#include <Scenes/ReadingScene.hpp>

#include <Game/Tuning.hpp>
#include <Motion/CardMotion.hpp>
#include <Scenes/TitleScene.hpp>
#include <Table/CameraRig.hpp>
#include <Table/TableCard.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <string>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;
    using Tsukino::Input::KeyCode;

    namespace {
        constexpr size_t kNone         = static_cast<size_t>(-1);


        //! 日付の文字列から乱数の種を作ります（同じ日なら同じ種）。
        std::uint32_t DailySeed(const std::string& today) {
            return static_cast<std::uint32_t>(std::hash<std::string>{}("tarot-daily-" + today));
        }

        bool PointerHovered(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity e) {
            if(e == entt::null) {
                return false;
            }
            const auto* pointer = registry.try_get<PointerTargetComponent>(e);
            return pointer && pointer->hovered;
        }

        bool PointerClicked(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity e) {
            if(e == entt::null) {
                return false;
            }
            const auto* pointer = registry.try_get<PointerTargetComponent>(e);
            return pointer && pointer->clicked;
        }
    }    // namespace

    ReadingScene::ReadingScene(ReadingOptions options)
        : m_options(std::move(options))
        , m_deck(m_options.daily ? DailySeed(TodayText()) : MakeSeed()) {
        if(m_options.daily) {
            m_options.spread = SpreadId::OneOracle;
        }
        if(m_options.replay) {
            m_options.spread = m_options.replayEntry.spread;
        }
    }

    void ReadingScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        UI::AddUIMotionSystems(m_scene);
        Fx::SetupUI(m_scene);
        m_camera = CreateTableSet(m_scene);
        PlayMusic(GetEngineContext(m_scene), MusicMood::Reading);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        UI::Vignette(m_scene, 1);

        // 札の範囲にカメラを合わせる（右に結果の紙の場所を空ける）
        const auto&    spread = GetSpread(m_options.spread);
        hlslpp::float2 lo(1e9f, 1e9f), hi(-1e9f, -1e9f);
        for(const auto& p : spread.positions) {
            lo = hlslpp::min(lo, hlslpp::float2(p.x, p.z));
            hi = hlslpp::max(hi, hlslpp::float2(p.x, p.z));
            Slot slot;
            slot.position = hlslpp::float3(p.x, p.crossed ? 0.012f : 0.0f, p.z);
            m_slots.push_back(slot);
        }
        FrameCards(m_scene, m_camera, lo, hi, Tuning().frameLeftShare);

        // 結果の紙
        std::string kicker = SpreadName(m_options.spread);
        if(m_options.daily) {
            kicker = Text("reading.kicker.daily", {{"date", MonthDayText(TodayText())}});
        } else if(m_options.replay) {
            kicker = Text("reading.kicker.replay", {{"time", m_options.replayEntry.time}, {"spread", SpreadName(m_options.spread)}});
        }
        m_panel.Create(m_scene, kicker, Text("reading.footer"));
        if(m_options.replay) {
            m_panel.ShowIntro(m_scene, SpreadTagline(m_options.spread), Text("reading.replay.body"));
        } else if(m_options.daily) {
            m_panel.ShowIntro(m_scene, Text("reading.daily.heading"), Text("reading.daily.body"));
        } else {
            m_panel.ShowIntro(m_scene, SpreadTagline(m_options.spread), Text("reading.intro"));
        }

        // 画面下の操作
        m_back = UI::Image(m_scene, UI::NameTag(1), hlslpp::float2(846, 600), 24, entt::null, true, 0.78f);
        UI::TagLabel(m_scene, m_back, UI::NameTag(1), 0.78f, Text("reading.back"), 0.42f, 34);
        UI::AddFloat(m_scene, m_back, 7, true, 2.0f);

        Deal();
        m_revealAt.assign(m_slots.size(), -1.0f);
        CreateTags();
        Fx::AddGlint(m_scene, m_panel.Root(), 5);
        Tsukino::Core::Log::Info(std::string("ReadingScene: ") + spread.key + (m_options.daily ? " (daily)" : "") + (m_options.replay ? " (replay)" : ""));
    }

    void ReadingScene::Deal() {
        // 手元（画面の手前の外）から、1 枚ずつ間を置いて放物線で置いていく
        auto&                registry = m_scene.GetRegistry();
        const auto&          rig      = registry.GetComponent<CameraRigComponent>(m_camera);
        const hlslpp::float3 eye      = RigEye(rig.targetFocus, rig.targetDistance, rig.pitch);
        const hlslpp::float3 hand     = hlslpp::float3(float(rig.targetFocus.x) - 0.6f, 0.25f, float(eye.z) + 0.9f);
        const auto&          spread   = GetSpread(m_options.spread);

        for(size_t i = 0; i < m_slots.size(); ++i) {
            DrawnCard drawn = m_options.replay ? m_options.replayEntry.cards[i] : m_deck.Draw();
            while(m_options.forceMajor && !m_options.replay && AllCards()[drawn.index].arcana != Arcana::Major) {
                drawn = m_deck.Draw();    // 撮影用: 大アルカナが出るまで引き直す
            }
            const bool      faceUp = m_options.replay;
            const auto&     p      = spread.positions[i];
            auto  card   = CreateTableCard(m_scene, drawn.index, drawn.reversed, hand + hlslpp::float3(0.0f, 0.01f * i, 0.0f), p.yaw + 0.4f, false);
            auto& state  = registry.GetComponent<TableCardComponent>(card);
            auto& motion = registry.GetComponent<CardMotionComponent>(card);
            state.yaw             = p.yaw;
            state.faceUp          = faceUp;
            motion.targetPosition = m_slots[i].position;
            motion.targetRotation = CardRotation(p.yaw, drawn.reversed, faceUp);
            const auto& t = Tuning();
            StartFlight(motion, t.dealStart + t.dealInterval * i, t.deal.seconds, t.deal.arc, t.deal.punch);
            m_slots[i].card = card;
            Tsukino::Core::Log::Info(std::string("deal: ") + spread.key + "[" + std::to_string(i) + "] = " + AllCards()[drawn.index].id + (drawn.reversed ? " (reversed)" : ""));
        }
        m_finished = m_options.replay;
    }

    namespace {
        //! 卓の上の四角（x, z の範囲）です。
        struct Rect {
            float x0, z0, x1, z1;
            bool  Overlaps(const Rect& o) const { return x0 < o.x1 && o.x0 < x1 && z0 < o.z1 && o.z0 < z1; }
        };

        //! 札の卓の上の四角（横向きの札は縦横を入れ替える）。
        Rect CardRect(const SpreadPosition& p) {
            const float hw = (p.crossed ? kCardHeight : kCardWidth) * 0.5f;
            const float hh = (p.crossed ? kCardWidth : kCardHeight) * 0.5f;
            return {p.x - hw, p.z - hh, p.x + hw, p.z + hh};
        }

        //! 名札を吊るす縁の点（卓の上）と、名札の左上からその点までのずれ（UI）。side: 0 上, 1 左, 2 右, 3 下。
        void TagAnchor(const Rect& card, int side, float w, float h, hlslpp::float3& edge, hlslpp::float2& offset) {
            const float cx = (card.x0 + card.x1) * 0.5f;
            const float cz = (card.z0 + card.z1) * 0.5f;
            switch(side) {
                case 0: edge = hlslpp::float3(cx, 0.0f, card.z1 + 0.02f), offset = hlslpp::float2(w * 0.5f, h * 0.92f); break;
                case 1: edge = hlslpp::float3(card.x0 - 0.03f, 0.0f, cz), offset = hlslpp::float2(w, h * 0.62f); break;
                case 2: edge = hlslpp::float3(card.x1 + 0.03f, 0.0f, cz), offset = hlslpp::float2(0.0f, h * 0.62f); break;
                default: edge = hlslpp::float3(cx, 0.0f, card.z0 - 0.02f), offset = hlslpp::float2(w * 0.5f, h * 0.3f); break;
            }
        }

        //! 画面（UI の座標）の四角です。
        struct Box {
            float x0, y0, x1, y1;
            float Overlap(const Box& o) const {
                const float w = std::min(x1, o.x1) - std::max(x0, o.x0);
                const float h = std::min(y1, o.y1) - std::max(y0, o.y0);
                return (w > 0.0f && h > 0.0f) ? w * h : 0.0f;
            }
        };

        //! カメラが目標の位置に着いたときの、卓の上の点の UI の座標（名札の置き場所を、カメラが寄り切る前に決めるため）。
        hlslpp::float2 ProjectAtRest(const CameraRigComponent& rig, const hlslpp::float3& p) {
            constexpr float      kTanY   = 0.41421356f;
            constexpr float      kTanX   = kTanY * 16.0f / 9.0f;
            const hlslpp::float3 eye     = RigEye(rig.targetFocus, rig.targetDistance, rig.pitch);
            const hlslpp::float3 forward = hlslpp::float3(0.0f, -std::sin(rig.pitch), std::cos(rig.pitch));
            const hlslpp::float3 up      = hlslpp::float3(0.0f, std::cos(rig.pitch), std::sin(rig.pitch));
            const hlslpp::float3 d       = p - eye;
            const float          depth   = std::max(float(hlslpp::dot(d, forward)), 0.01f);
            return hlslpp::float2(640.0f + float(d.x) / (depth * kTanX) * 640.0f, 360.0f - float(hlslpp::dot(d, up)) / (depth * kTanY) * 360.0f);
        }
    }    // namespace

    void ReadingScene::CreateTags() {
        if(m_slots.size() <= 1) {
            return;    // 1 枚だけなら名札は要らない
        }
        // 引いた画ほど名札を小さく
        const auto& rig    = m_scene.GetRegistry().GetComponent<CameraRigComponent>(m_camera);
        const auto& t      = Tuning();
        const float scale  = std::clamp(t.tagScaleBase / rig.targetDistance, t.tagScaleMin, t.tagScaleMax);
        const auto& spread = GetSpread(m_options.spread);

        //-------------------------------------------------------------
        // 名札の置き場所は、カメラが寄り切ったときの画面の上で決める。
        // 札の画面の四角・置いた名札・画面の端・結果の紙とぶつからない縁を、上・左・右・下の順に探す。
        // どこもぶつかるときは、重なりがいちばん小さい縁にする
        //-------------------------------------------------------------
        std::vector<Rect> cards;
        std::vector<Box>  cardBoxes, placed;
        for(const auto& p : spread.positions) {
            const Rect r = CardRect(p);
            cards.push_back(r);
            Box b{1e9f, 1e9f, -1e9f, -1e9f};
            for(const auto& corner : {hlslpp::float3(r.x0, 0, r.z0), hlslpp::float3(r.x1, 0, r.z0), hlslpp::float3(r.x0, 0, r.z1), hlslpp::float3(r.x1, 0, r.z1)}) {
                const hlslpp::float2 ui = ProjectAtRest(rig, corner);
                b                       = {std::min(b.x0, float(ui.x)), std::min(b.y0, float(ui.y)), std::max(b.x1, float(ui.x)), std::max(b.y1, float(ui.y))};
            }
            cardBoxes.push_back(b);
        }
        const Box screen{8.0f, 8.0f, 812.0f, 712.0f};    // 右は結果の紙の手前まで
        auto      tagBox = [&](size_t i, int side, float w, float h) {
            hlslpp::float3 edge;
            hlslpp::float2 offset;
            TagAnchor(cards[i], side, w, h, edge, offset);
            const hlslpp::float2 tl = ProjectAtRest(rig, edge) - offset;
            // 紐を除いた紙の部分（make_name_tag の紙は上 4 割より下）に、少し余白を足す
            return Box{float(tl.x) + w * 0.06f - 4.0f, float(tl.y) + h * 0.42f - 4.0f, float(tl.x) + w * 0.94f + 4.0f, float(tl.y) + h * 0.95f + 4.0f};
        };
        for(size_t i = 0; i < m_slots.size(); ++i) {
            const auto& image = UI::NameTag(static_cast<int>(i));
            auto        tag   = UI::Image(m_scene, image, hlslpp::float2(-500, -500), 10, entt::null, false, scale);
            UI::TagLabel(m_scene, tag, image, scale, PositionName(m_options.spread, i), 0.7f * scale, 12);
            UI::AddFloat(m_scene, tag, 40 + static_cast<int>(i), false, 1.6f);
            UITweenUtility::FadeIn(m_scene.GetRegistry(), tag, t.dealStart + t.dealInterval * i + t.deal.seconds, 0.4f);
            m_slots[i].tag       = tag;
            m_slots[i].tagWidth  = image.width * scale;
            m_slots[i].tagHeight = image.height * scale;

            // 上・左・右・下の順に、ぶつからない縁を探す（横向きの札は右から）
            const int  order[2][4] = {{0, 1, 2, 3}, {2, 3, 0, 1}};
            const int* sides       = order[spread.positions[i].crossed ? 1 : 0];
            int        chosen      = sides[0];
            float      best        = 1e30f;
            for(int k = 0; k < 4; ++k) {
                const Box b       = tagBox(i, sides[k], m_slots[i].tagWidth, m_slots[i].tagHeight);
                const float area  = (b.x1 - b.x0) * (b.y1 - b.y0);
                float       score = (area - b.Overlap(screen)) * 4.0f;    // 画面の外・結果の紙にかかる分は重く数える
                for(size_t j = 0; j < cardBoxes.size(); ++j) {
                    score += j == i ? 0.0f : b.Overlap(cardBoxes[j]);
                }
                for(const auto& p : placed) {
                    score += b.Overlap(p) * 2.0f;
                }
                if(score < best - 0.5f) {
                    best   = score;
                    chosen = sides[k];
                }
                if(best <= 0.5f) {
                    break;    // どこにもかからない
                }
            }
            m_slots[i].tagSide = chosen;
            placed.push_back(tagBox(i, chosen, m_slots[i].tagWidth, m_slots[i].tagHeight));
        }
        UpdateTags();
    }

    void ReadingScene::UpdateTags() {
        const auto& spread = GetSpread(m_options.spread);
        for(size_t i = 0; i < m_slots.size(); ++i) {
            const Slot& slot = m_slots[i];
            if(slot.tag == entt::null) {
                continue;
            }
            // 選んだ縁の点を画面へ写し、名札をその縁に沿わせる（CreateTags で選んだときと同じ置き方）
            hlslpp::float3 edge;
            hlslpp::float2 offset;
            TagAnchor(CardRect(spread.positions[i]), slot.tagSide, slot.tagWidth, slot.tagHeight, edge, offset);
            hlslpp::float2 ui;
            if(WorldToUI(m_scene, m_camera, edge, ui)) {
                UI::SetFloatBase(m_scene, slot.tag, ui - offset);
            }
        }
    }

    size_t ReadingScene::SlotOf(Tsukino::ECS::Entity card) const {
        for(size_t i = 0; i < m_slots.size(); ++i) {
            if(m_slots[i].card == card) {
                return i;
            }
        }
        return kNone;
    }

    void ReadingScene::UpdateHover(Tsukino::ECS::Entity picked) {
        auto& registry = m_scene.GetRegistry();
        for(size_t i = 0; i < m_slots.size(); ++i) {
            auto& state  = registry.GetComponent<TableCardComponent>(m_slots[i].card);
            auto& motion = registry.GetComponent<CardMotionComponent>(m_slots[i].card);
            if(motion.flying || i == m_focused) {
                continue;
            }
            // 浮かせるのは目標だけ。実際の動きは CardMotionSystem の指数追従に任せる
            state.hovered         = (m_slots[i].card == picked) && m_focused == kNone;
            motion.targetPosition = m_slots[i].position + hlslpp::float3(0.0f, state.hovered ? Tuning().hoverLift : 0.0f, 0.0f);
            motion.targetScale    = state.hovered ? Tuning().hoverScale : 1.0f;
        }
    }

    void ReadingScene::ShowSlot(size_t slot) {
        auto&       registry = m_scene.GetRegistry();
        const auto& state    = registry.GetComponent<TableCardComponent>(m_slots[slot].card);
        m_panel.ShowCard(m_scene, m_slots.size() > 1 ? PositionName(m_options.spread, slot) : Text("reading.single"), PositionHint(m_options.spread, slot),
                         state.cardIndex, state.reversed);
    }

    void ReadingScene::Flip(size_t slot) {
        auto& registry = m_scene.GetRegistry();
        auto& state    = registry.GetComponent<TableCardComponent>(m_slots[slot].card);
        auto& motion   = registry.GetComponent<CardMotionComponent>(m_slots[slot].card);
        // 少し持ち上げてから、カードの縦の軸で返して置く
        state.faceUp          = true;
        motion.targetRotation = CardRotation(state.yaw, state.reversed, true);
        StartFlight(motion, 0.0f, Tuning().flip.seconds, Tuning().flip.arc, Tuning().flip.punch);
        ShowSlot(slot);
        m_revealAt[slot] = m_time + Tuning().flip.seconds * 0.82f;    // 返り切る瞬間に光らせる

        bool all = true;
        for(const auto& s : m_slots) {
            all = all && registry.GetComponent<TableCardComponent>(s.card).faceUp;
        }
        if(all && !m_finished) {
            OnAllRevealed();
        }
    }

    void ReadingScene::Focus(size_t slot) {
        Unfocus();
        auto&              registry = m_scene.GetRegistry();
        const auto&        state    = registry.GetComponent<TableCardComponent>(m_slots[slot].card);
        auto&              motion   = registry.GetComponent<CardMotionComponent>(m_slots[slot].card);
        hlslpp::float3     position;
        hlslpp::quaternion rotation;
        FocusPose(m_scene, m_camera, state.reversed, position, rotation);
        motion.targetPosition = position;
        motion.targetRotation = rotation;
        motion.targetScale    = 1.0f;
        StartFlight(motion, 0.0f, Tuning().focus.seconds, Tuning().focus.arc, Tuning().focus.punch);
        m_focused = slot;
        // 手に取った札に名札が重ならないよう隠す
        for(const auto& s : m_slots) {
            if(s.tag != entt::null) {
                UITweenUtility::FadeOut(registry, s.tag, 0.0f, 0.2f);
            }
        }
        ShowSlot(slot);
    }

    void ReadingScene::Unfocus() {
        if(m_focused == kNone) {
            return;
        }
        auto&       registry  = m_scene.GetRegistry();
        const auto& state     = registry.GetComponent<TableCardComponent>(m_slots[m_focused].card);
        auto&       motion    = registry.GetComponent<CardMotionComponent>(m_slots[m_focused].card);
        motion.targetPosition = m_slots[m_focused].position;
        motion.targetRotation = CardRotation(state.yaw, state.reversed, true);
        StartFlight(motion, 0.0f, Tuning().unfocus.seconds, Tuning().unfocus.arc, Tuning().unfocus.punch);
        m_focused = kNone;
        for(const auto& s : m_slots) {
            if(s.tag != entt::null) {
                UITweenUtility::FadeIn(registry, s.tag, 0.3f, 0.3f);
            }
        }
    }

    void ReadingScene::OnAllRevealed() {
        m_finished = true;
        // 「もう一度」の封蝋（記録の見返しでは出さない）
        if(!m_options.replay) {
            m_again = UI::Image(m_scene, UI::Images::kWaxSeal, hlslpp::float2(1134, 586), 26, entt::null, true, 0.92f);
            UI::Label(m_scene, Text("reading.again"), hlslpp::float2(62, 50), UI::TextStyle::Seal, m_again, 36, 0.0f, 0.0f, HorizontalAlign::Center);
            UI::AddFloat(m_scene, m_again, 9, true, 2.5f);
            UITweenUtility::FadeIn(m_scene.GetRegistry(), m_again, 0.6f, 0.4f);
            UITweenUtility::Punch(m_scene.GetRegistry(), m_again, 0.2f, 0.5f);
        }

        // 記録する（今日の一枚は 1 日 1 回だけ。撮影用の自動めくりでは残さない）
        if(m_options.replay || m_options.autoFlip) {
            return;
        }
        HistoryEntry entry;
        entry.time   = NowText();
        entry.spread = m_options.spread;
        entry.daily  = m_options.daily;
        for(const auto& s : m_slots) {
            const auto& state = m_scene.GetRegistry().GetComponent<TableCardComponent>(s.card);
            entry.cards.push_back({state.cardIndex, state.reversed});
        }
        if(m_options.daily) {
            const std::string today = TodayText();
            for(const auto& e : LoadHistory()) {
                if(e.daily && e.time.rfind(today, 0) == 0) {
                    return;
                }
            }
        }
        AppendHistory(entry);
    }

    void ReadingScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_time += deltaTime;
        auto& registry = m_scene.GetRegistry();
        auto& input    = *GetEngineContext(m_scene).inputSystem;

        // 画面の UI の上では札を選ばない
        const bool overUI = m_panel.IsHovered(m_scene) || PointerHovered(registry, m_back) || PointerHovered(registry, m_again);
        const auto picked = overUI ? entt::null : PickTableCard(m_scene, m_camera);
        UpdateHover(picked);

        // 左右どちらのクリックでも同じ：手に取っていれば戻す。卓の札なら、伏せた札はめくり、表の札は手に取る
        const bool clicked = input.IsKeyPressed(KeyCode::LButton) || input.IsKeyPressed(KeyCode::RButton);
        if(clicked && !overUI) {
            const size_t slot = SlotOf(picked);
            if(m_focused != kNone) {
                Unfocus();
            } else if(slot != kNone && !registry.GetComponent<CardMotionComponent>(picked).flying) {
                if(registry.GetComponent<TableCardComponent>(picked).faceUp) {
                    Focus(slot);
                } else {
                    Flip(slot);
                }
            }
        }

        // 撮影用: 配り終えたら 1 枚ずつめくり、最後に 1 枚目を手に取る
        const float dealt = Tuning().dealStart + Tuning().dealInterval * m_slots.size() + Tuning().deal.seconds + 0.5f;
        auto        at    = [&](float t) { return m_time >= t && m_time - deltaTime < t; };
        if(m_options.autoFlip && !m_options.replay) {
            for(size_t i = 0; i < m_slots.size(); ++i) {
                if(at(dealt + 0.45f * i)) {
                    Flip(i);
                }
            }
        }
        if(m_options.autoFocus && at(dealt + 0.45f * m_slots.size() + 0.8f)) {
            Focus(0);
        }

        // 札が返り切った瞬間の光（大アルカナは強い演出）
        for(size_t i = 0; i < m_revealAt.size(); ++i) {
            if(m_revealAt[i] >= 0.0f && m_time >= m_revealAt[i]) {
                m_revealAt[i]     = -1.0f;
                const auto& state = registry.GetComponent<TableCardComponent>(m_slots[i].card);
                Fx::CardRevealed(m_scene, m_slots[i].card, m_slots[i].position, AllCards()[state.cardIndex].arcana == Arcana::Major, m_camera);
            }
        }

        m_scene.Update(deltaTime);
        UpdateTags();

        if(PointerClicked(registry, m_again) || PointerClicked(registry, m_back)) {
            Fx::UIBurst(m_scene, Fx::MouseUI(m_scene));
        }
        if(PointerClicked(registry, m_again)) {
            api.ChangeScene(std::make_unique<ReadingScene>(m_options));
            return;
        }
        if(PointerClicked(registry, m_back) || input.IsKeyPressed(KeyCode::Escape)) {
            api.ChangeScene(std::make_unique<TitleScene>());
            return;
        }
    }

}    // namespace Tarot
