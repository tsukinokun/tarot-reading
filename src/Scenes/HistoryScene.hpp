//----------------------------------------------------------------------------
//! @file   HistoryScene.hpp
//! @brief  占いの記録（新しい順に短冊を並べ、押すとその日の札を見返す）
//----------------------------------------------------------------------------
#pragma once
#include <Tarot/History.hpp>
#include <UI/ResultPanel.hpp>

#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <vector>

namespace Tarot {

    class HistoryScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void Rebuild();                  // m_first から見える分の短冊を作り直す
        void ShowSummary(size_t entry);  // 結果の紙に、その回の札を書く

        std::vector<HistoryEntry>         m_entries;    // 新しい順
        size_t                            m_first   = 0;
        size_t                            m_hovered = static_cast<size_t>(-1);
        std::vector<Tsukino::ECS::Entity> m_slips;       // 見えている短冊（m_first から順）
        std::vector<Tsukino::ECS::Entity> m_parts;       // 作り直すときに消す物（短冊と文字）
        Tsukino::ECS::Entity              m_back    = entt::null;
        UI::ResultPanel                   m_panel;
    };

}    // namespace Tarot
