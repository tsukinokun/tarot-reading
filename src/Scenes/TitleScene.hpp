//----------------------------------------------------------------------------
//! @file   TitleScene.hpp
//! @brief  最初の画面（スプレッド 7 種・今日の一枚・カード図鑑・占いの記録への入口）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <hlsl++.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace Tarot {

    class TitleScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;
        void OnExit() override {}

        //! 撮影用：開いて少ししたら、山札を切って表の札を引き直します（起動引数 --title-shuffle）。
        static void SetAutoShuffle(bool on) { AutoShuffle() = on; }

    protected:
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

    private:
        using SceneFactory = std::function<std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>()>;

        static bool& AutoShuffle() {
            static bool on = false;
            return on;
        }

        //! クリックできる入口（札・短冊・名札）です。
        struct Entry {
            Tsukino::ECS::Entity entity = entt::null;
            SceneFactory         open;
        };

        void CreateTable();
        void CreateSpreadCharms();
        void CreateOtherSpreads();
        void CreateModeTags();

        //! 卓の札のホバーとクリック（扇の山札は切り混ぜ、表の札は引き直す）。
        void UpdateTableCards(bool overUI);
        //! 扇に広げた山札を中央に集めて切り、また広げます。
        void Shuffle();
        //! 表の札を伏せてから、別の札を引いて表にします（delay 秒後に始める）。
        void Redraw(float delay);
        //! 引いた札の名前と言葉を、タイトルの紙の副題の行にささやきます。
        void ShowOmen(int cardIndex);
        //! seconds 秒後に action を呼びます。
        void Later(float seconds, std::function<void()> action);

        //! 卓に置いた札と、元の位置・向きです。
        struct TableSlot {
            Tsukino::ECS::Entity card = entt::null;
            hlslpp::float3       home = hlslpp::float3(0, 0, 0);
            float                yaw  = 0.0f;
        };

        std::vector<Entry> m_entries;
        SceneFactory       m_pending;              // 押された入口（弾ませてから移る）
        float              m_pendingTime = 0.0f;

        Tsukino::ECS::Entity   m_camera = entt::null;
        Tsukino::ECS::Entity   m_title  = entt::null;    // タイトルの紙（下の札を押させない）
        std::vector<TableSlot> m_fan;                   // 扇の山札（裏向き）
        TableSlot              m_face;                  // 表の札
        Tsukino::ECS::Entity   m_subtitle   = entt::null;    // タイトルの紙の副題（引いた札の言葉もここにささやく）
        int                    m_omenSerial = 0;             // 何度目のささやきか（古いささやきの戻しを無視する）
        float                  m_busy = 0.0f;           // 札が演出中の残り時間（その間は押せない）
        std::vector<std::pair<float, std::function<void()>>> m_later;
    };

}    // namespace Tarot
