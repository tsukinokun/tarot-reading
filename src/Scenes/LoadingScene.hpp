//----------------------------------------------------------------------------
//! @file   LoadingScene.hpp
//! @brief  起動時の読み込み画面（素材を裏で読み、GPU へ少しずつ送ってからタイトルへ）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/Asset/AssetHandle.hpp>
#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <deque>
#include <functional>
#include <memory>

namespace Tsukino::Asset {
    class AssetLoadQueue;
}

namespace Tarot {

    class LoadingScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        using SceneFactory = std::function<std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>()>;

        //! @param  [in] next 読み終えたら進む画面を作る関数。
        explicit LoadingScene(SceneFactory next);
        ~LoadingScene() override;

        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        void UploadTextures(float budgetSeconds);

        SceneFactory                                    m_next;
        std::unique_ptr<Tsukino::Asset::AssetLoadQueue> m_queue;
        std::deque<Tsukino::Asset::AssetHandle>         m_pendingUploads;
        size_t                                          m_uploaded = 0;
        float                                           m_elapsed  = 0.0f;
        float                                           m_shown    = 0.0f;    // 表示している進み具合（なめらかに追う）
        bool                                            m_leaving  = false;
        Tsukino::ECS::Entity                            m_line     = entt::null;
        Tsukino::ECS::Entity                            m_percent  = entt::null;
        Tsukino::ECS::Entity                            m_glow     = entt::null;    // 蝋燭の光の玉
    };

}    // namespace Tarot
