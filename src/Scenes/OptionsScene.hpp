//----------------------------------------------------------------------------
//! @file   OptionsScene.hpp
//! @brief  設定の画面（言語・音量・演出・画質・カメラの漂い）
//----------------------------------------------------------------------------
#pragma once
#include <UI/Widgets.hpp>

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

namespace Tarot {

    class OptionsScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        UI::ChoiceRow        m_language;
        UI::Slider           m_master;
        UI::Slider           m_bgm;
        UI::ChoiceRow        m_effects;
        UI::ChoiceRow        m_quality;
        UI::ChoiceRow        m_drift;
        Tsukino::ECS::Entity m_back = entt::null;
    };

}    // namespace Tarot
