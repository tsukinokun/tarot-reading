//----------------------------------------------------------------------------
//! @file   ReadingScene.cpp
//! @brief  札を配ってめくり、意味を読む画面の実装
//! @note   左クリック: 伏せた札をめくる／表の札を手に取る（もう一度で戻す）。右クリック: 戻す。Esc: タイトルへ
//----------------------------------------------------------------------------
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

        constexpr const char* kFooter = "左クリック　めくる・手に取る\n右クリック　手元から戻す　　Esc　タイトルへ";

        //! 日付の文字列から乱数の種を作ります（同じ日なら同じ種）。
        std::uint32_t DailySeed(const std::string& today) {
            return static_cast<std::uint32_t>(std::hash<std::string>{}("tarot-daily-" + today));
        }

        //! 2026-12-06 → 12月6日
        std::string MonthDay(const std::string& date) {
            if(date.size() < 10) {
                return date;
            }
            return std::to_string(std::stoi(date.substr(5, 2))) + "月" + std::to_string(std::stoi(date.substr(8, 2))) + "日";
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
        m_camera = CreateTableSet(m_scene);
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
        std::string kicker = spread.name;
        if(m_options.daily) {
            kicker = "今日の一枚　" + MonthDay(TodayText());
        } else if(m_options.replay) {
            kicker = "記録　" + m_options.replayEntry.time + "　" + spread.name;
        }
        m_panel.Create(m_scene, kicker, kFooter);
        if(m_options.replay) {
            m_panel.ShowIntro(m_scene, spread.tagline, "あの日に引いた札です。札を押すと、手に取って意味を読み返せます。");
        } else if(m_options.daily) {
            m_panel.ShowIntro(m_scene, "今日のあなたへの一枚", "一日にひとつだけの札です。そっと触れて、めくってください。");
        } else {
            m_panel.ShowIntro(m_scene, spread.tagline,
                              "札に触れて、好きな順にめくってください。めくった札を押すと、手に取って大きく見られます。");
        }

        // 画面下の操作
        m_back = UI::Image(m_scene, UI::NameTag(1), hlslpp::float2(846, 600), 24, entt::null, true, 0.78f);
        UI::TagLabel(m_scene, m_back, UI::NameTag(1), 0.78f, "札を選び直す", 0.42f, 34);
        UI::AddFloat(m_scene, m_back, 7, true, 2.0f);

        Deal();
        CreateTags();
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
            const DrawnCard drawn  = m_options.replay ? m_options.replayEntry.cards[i] : m_deck.Draw();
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
            Tsukino::Core::Log::Info(std::string("deal: ") + p.name + " = " + AllCards()[drawn.index].id + (drawn.reversed ? " (reversed)" : ""));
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

        //! 名札を吊るす縁の点（卓の上）と、そこから見た名札の四角。side: 0 上, 1 左, 2 右, 3 下。
        //! tw / th は名札の卓の上での幅・奥行き。名札の UI の位置の決め方（UpdateTags）と揃える。
        Rect TagRect(const Rect& card, int side, float tw, float th) {
            const float cx = (card.x0 + card.x1) * 0.5f;
            const float cz = (card.z0 + card.z1) * 0.5f;
            switch(side) {
                case 0: return {cx - tw * 0.5f, card.z1 + 0.02f, cx + tw * 0.5f, card.z1 + 0.02f + th * 0.92f};
                case 1: return {card.x0 - 0.03f - tw, cz - th * 0.38f, card.x0 - 0.03f, cz + th * 0.62f};
                case 2: return {card.x1 + 0.03f, cz - th * 0.38f, card.x1 + 0.03f + tw, cz + th * 0.62f};
                default: return {cx - tw * 0.5f, card.z0 - 0.02f - th * 0.7f, cx + tw * 0.5f, card.z0 - 0.02f + th * 0.3f};
            }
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

        // UI の 1px が卓の上で何 m か（注視点の距離で近似。奥行きは斜めに見るぶん伸ばす）
        const float wpp      = 2.0f * 0.41421356f * rig.targetDistance / 720.0f;
        // 卓の上の z での画面の左端・結果の紙の手前の x（手前ほどカメラに近く、写る幅が狭い）
        auto onScreen = [&](const Rect& r) {
            const float z        = (r.z0 + r.z1) * 0.5f;
            const float depth    = rig.targetDistance + (z - float(rig.targetFocus.z)) * std::cos(rig.pitch);
            const float visibleW = 2.0f * 0.41421356f * (16.0f / 9.0f) * depth;
            const float left     = float(rig.targetFocus.x) - visibleW * 0.5f;
            return r.x0 >= left + 0.08f && r.x1 <= left + visibleW * 0.62f;
        };

        std::vector<Rect> cards, placed;
        for(const auto& p : spread.positions) {
            cards.push_back(CardRect(p));
        }
        for(size_t i = 0; i < m_slots.size(); ++i) {
            const auto& image = UI::NameTag(static_cast<int>(i));
            auto        tag   = UI::Image(m_scene, image, hlslpp::float2(-500, -500), 10, entt::null, false, scale);
            UI::TagLabel(m_scene, tag, image, scale, spread.positions[i].name, 0.7f * scale, 12);
            UI::AddFloat(m_scene, tag, 40 + static_cast<int>(i), false, 1.6f);
            UITweenUtility::FadeIn(m_scene.GetRegistry(), tag, t.dealStart + t.dealInterval * i + t.deal.seconds, 0.4f);
            m_slots[i].tag       = tag;
            m_slots[i].tagWidth  = image.width * scale;
            m_slots[i].tagHeight = image.height * scale;

            // 上・左・右・下の順に、ほかの札・置いた名札・画面の端とぶつからない所を探す（横向きの札は右から）
            const float tw         = m_slots[i].tagWidth * wpp;
            const float th         = m_slots[i].tagHeight * wpp / std::sin(rig.pitch);
            const int   order[2][4] = {{0, 1, 2, 3}, {2, 3, 0, 1}};
            const int*  sides      = order[spread.positions[i].crossed ? 1 : 0];
            int         chosen     = sides[0];
            for(int k = 0; k < 4; ++k) {
                const Rect r  = TagRect(cards[i], sides[k], tw, th);
                bool       ok = onScreen(r);
                for(size_t j = 0; ok && j < cards.size(); ++j) {
                    ok = j == i || !r.Overlaps(cards[j]);
                }
                for(size_t j = 0; ok && j < placed.size(); ++j) {
                    ok = !r.Overlaps(placed[j]);
                }
                if(ok) {
                    chosen = sides[k];
                    break;
                }
            }
            m_slots[i].tagSide = chosen;
            placed.push_back(TagRect(cards[i], chosen, tw, th));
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
            // 選んだ縁の点を画面へ写し、名札をその縁に沿わせる（TagRect と同じ置き方）
            const Rect     card = CardRect(spread.positions[i]);
            const float    cx   = (card.x0 + card.x1) * 0.5f;
            const float    cz   = (card.z0 + card.z1) * 0.5f;
            const float    w    = slot.tagWidth;
            const float    h    = slot.tagHeight;
            hlslpp::float3 edge;
            hlslpp::float2 offset;
            switch(slot.tagSide) {
                case 0: edge = hlslpp::float3(cx, 0.0f, card.z1 + 0.02f), offset = hlslpp::float2(w * 0.5f, h * 0.92f); break;
                case 1: edge = hlslpp::float3(card.x0 - 0.03f, 0.0f, cz), offset = hlslpp::float2(w, h * 0.62f); break;
                case 2: edge = hlslpp::float3(card.x1 + 0.03f, 0.0f, cz), offset = hlslpp::float2(0.0f, h * 0.62f); break;
                default: edge = hlslpp::float3(cx, 0.0f, card.z0 - 0.02f), offset = hlslpp::float2(w * 0.5f, h * 0.3f); break;
            }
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
        const auto& position = GetSpread(m_options.spread).positions[slot];
        m_panel.ShowCard(m_scene, m_slots.size() > 1 ? position.name : std::string("いまのあなたへ"), position.hint, state.cardIndex, state.reversed);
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
            UI::Label(m_scene, "もう一度", hlslpp::float2(62, 50), UI::TextStyle::Seal, m_again, 36, 0.0f, 0.0f, HorizontalAlign::Center);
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

        if(input.IsKeyPressed(KeyCode::LButton) && !overUI) {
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
        if(input.IsKeyPressed(KeyCode::RButton)) {
            Unfocus();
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

        m_scene.Update(deltaTime);
        UpdateTags();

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
