//----------------------------------------------------------------------------
//! @file   TitleScene.hpp
//! @brief  最初の画面（スプレッド 7 種・今日の一枚・カード図鑑・占いの記録への入口）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace Tarot {

    class TitleScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        using SceneFactory = std::function<std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>()>;

        //! クリックできる入口（札・短冊・名札）です。
        struct Entry {
            Tsukino::ECS::Entity entity = entt::null;
            SceneFactory         open;
        };

        void CreateTable();
        void CreateSpreadCharms();
        void CreateOtherSpreads();
        void CreateModeTags();

        std::vector<Entry> m_entries;
        SceneFactory       m_pending;              // 押された入口（弾ませてから移る）
        float              m_pendingTime = 0.0f;
    };

}    // namespace Tarot
