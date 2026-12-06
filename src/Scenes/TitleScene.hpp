//----------------------------------------------------------------------------
//! @file   TitleScene.hpp
//! @brief  スプレッドを選ぶ最初の画面（いまは起動確認用の仮の中身）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <array>

namespace Tarot {

    class TitleScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void CreateText(Tsukino::ECS::Scene& scene);

        std::array<Tsukino::ECS::Entity, 3> m_charms{};    // スプレッドの札（月・三つの星・十字）
    };

}    // namespace Tarot
