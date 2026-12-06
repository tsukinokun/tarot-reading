//----------------------------------------------------------------------------
//! @file   GalleryScene.hpp
//! @brief  カード図鑑（組ごとに札を卓へ並べ、1 枚ずつ手に取って正逆の意味を読む）
//----------------------------------------------------------------------------
#pragma once
#include <Tarot/CardData.hpp>
#include <UI/ResultPanel.hpp>

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <hlsl++.h>

#include <array>
#include <vector>

namespace Tarot {

    class GalleryScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        //! @param  [in] autoFocus 並べ終えたら 1 枚目を手に取る（撮影用）。
        explicit GalleryScene(bool autoFocus = false)
            : m_autoFocus(autoFocus) {}

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void ShowArcana(Arcana arcana);
        void Focus(int card);
        void Unfocus();
        void ToggleReversed();
        hlslpp::float3 HandPosition();

        bool                                  m_autoFocus = false;
        float                                 m_time      = 0.0f;
        Arcana                                m_arcana    = Arcana::Major;
        Tsukino::ECS::Entity                  m_camera    = entt::null;
        Tsukino::ECS::Entity                  m_back      = entt::null;
        Tsukino::ECS::Entity                  m_turn      = entt::null;    // 「逆さに」の封蝋
        std::array<Tsukino::ECS::Entity, 5>   m_tabs{};
        std::array<Tsukino::ECS::Entity, kCardCount> m_cards{};
        std::array<hlslpp::float3, kCardCount>       m_home{};             // 並べたときの置き場所
        int                                   m_focused   = -1;
        UI::ResultPanel                       m_panel;
    };

}    // namespace Tarot
