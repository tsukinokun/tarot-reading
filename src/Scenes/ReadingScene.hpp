//----------------------------------------------------------------------------
//! @file   ReadingScene.hpp
//! @brief  札を配ってめくり、意味を読む画面（7 種のスプレッド・今日の一枚・記録の見返し）
//----------------------------------------------------------------------------
#pragma once
#include <Tarot/Deck.hpp>
#include <Tarot/History.hpp>
#include <Tarot/Spread.hpp>
#include <UI/ResultPanel.hpp>

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <hlsl++.h>

#include <vector>

namespace Tarot {

    //! 占いの画面の始め方です。
    struct ReadingOptions {
        SpreadId     spread    = SpreadId::ThreeCard;
        bool         daily     = false;    // 今日の一枚（日付から札が決まる）
        bool         replay    = false;    // 記録の見返し（replayEntry の札を表向きで並べる）
        HistoryEntry replayEntry;
        bool         autoFlip  = false;    // 配り終えたら自動で順にめくる（撮影用）
        bool         autoFocus = false;    // めくり終えたら 1 枚目を手に取る（撮影用）
        bool         forceMajor = false;   // 大アルカナだけを配る（演出の撮影用）
    };

    class ReadingScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        explicit ReadingScene(ReadingOptions options);

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        struct Slot {
            Tsukino::ECS::Entity card = entt::null;
            Tsukino::ECS::Entity tag  = entt::null;    // 札の上に吊るす名札
            hlslpp::float3       position;              // 卓の上の置き場所
            float                tagWidth  = 0.0f;
            float                tagHeight = 0.0f;
            int                  tagSide   = 0;        // 名札を吊るす縁（0 上, 1 左, 2 右, 3 下）。ほかの札とぶつからない所を選ぶ
        };

        void Deal();
        void CreateTags();
        void UpdateTags();
        void UpdateHover(Tsukino::ECS::Entity picked);
        void Flip(size_t slot);
        void Focus(size_t slot);
        void Unfocus();
        void ShowSlot(size_t slot);
        void OnAllRevealed();
        size_t SlotOf(Tsukino::ECS::Entity card) const;

        ReadingOptions       m_options;
        Deck                 m_deck;
        float                m_time     = 0.0f;
        bool                 m_finished = false;    // 全部めくり終えたか
        Tsukino::ECS::Entity m_camera   = entt::null;
        Tsukino::ECS::Entity m_again    = entt::null;    // 「もう一度」の封蝋
        Tsukino::ECS::Entity m_back     = entt::null;    // 「札を選び直す」の名札
        size_t               m_focused  = static_cast<size_t>(-1);
        std::vector<Slot>    m_slots;
        std::vector<float>   m_revealAt;    // 札が返り切る時刻（その瞬間に光らせる。負なら予約なし）
        UI::ResultPanel      m_panel;
    };

}    // namespace Tarot
