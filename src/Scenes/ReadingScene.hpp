//----------------------------------------------------------------------------
//! @file   ReadingScene.hpp
//! @brief  カードを配ってめくる画面（いまはスリーカード固定の動作確認版）
//----------------------------------------------------------------------------
#pragma once
#include <Tarot/Deck.hpp>

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <vector>

namespace Tarot {

    class ReadingScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! @param  [in] autoFlip 配り終えたら自動で順にめくるか（人がいない撮影用）。
        explicit ReadingScene(bool autoFlip = false);

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void Deal();
        void Flip(Tsukino::ECS::Entity card);
        void UpdateHover();
        void ShowCardText(Tsukino::ECS::Entity card);

        Deck                              m_deck;
        bool                              m_autoFlip = false;
        float                             m_time     = 0.0f;    // 配り始めてからの時間（秒）
        Tsukino::ECS::Entity              m_camera   = entt::null;
        Tsukino::ECS::Entity              m_hovered  = entt::null;
        Tsukino::ECS::Entity              m_nameText = entt::null;
        Tsukino::ECS::Entity              m_bodyText = entt::null;
        std::vector<Tsukino::ECS::Entity> m_cards;
        std::vector<Tsukino::ECS::Entity> m_pile;    // 山札の見た目（裏向きの板の束）
    };

}    // namespace Tarot
