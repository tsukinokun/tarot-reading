//----------------------------------------------------------------------------
//! @file   ResultPanel.hpp
//! @brief  画面右の結果の紙（ポジション名・カード名・正逆・キーワード・解説）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <string>

namespace Tarot::UI {

    //! 画面右に傾けて置く結果の紙です。札の上でのクリックと区別できるよう、紙自体がクリックを受けます。
    class ResultPanel {
    public:
        //! 紙を作ります。
        //! @param  [in,out] scene  シーン。
        //! @param  [in]     kicker 一番上の小さな見出し（スプレッド名など）。
        //! @param  [in]     footer 一番下の操作の案内。
        void Create(Tsukino::ECS::Scene& scene, const std::string& kicker, const std::string& footer);

        //! 札を選ぶ前の案内を出します。
        void ShowIntro(Tsukino::ECS::Scene& scene, const std::string& heading, const std::string& body);

        //! 札の意味を出します（解説は一文字ずつ）。
        //! @param  [in,out] scene     シーン。
        //! @param  [in]     position  ポジション名（空なら出さない）。
        //! @param  [in]     hint      ポジションの補足。
        //! @param  [in]     cardIndex AllCards() の添字。
        //! @param  [in]     reversed  逆位置か。
        void ShowCard(Tsukino::ECS::Scene& scene, const std::string& position, const std::string& hint, int cardIndex, bool reversed);

        //! 一番上の小さな見出しを書き換えます。
        void SetKicker(Tsukino::ECS::Scene& scene, const std::string& kicker);

        //! マウスが紙の上にあるか（札を選ぶ判定から外すのに使う）。
        bool IsHovered(Tsukino::ECS::Scene& scene) const;

        Tsukino::ECS::Entity Root() const { return m_root; }

    private:
        void SetText(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity e, const std::string& text);

        Tsukino::ECS::Entity m_root        = entt::null;
        Tsukino::ECS::Entity m_kicker      = entt::null;
        Tsukino::ECS::Entity m_heading     = entt::null;
        Tsukino::ECS::Entity m_hint        = entt::null;
        Tsukino::ECS::Entity m_cardName    = entt::null;
        Tsukino::ECS::Entity m_orientation = entt::null;
        Tsukino::ECS::Entity m_keywords    = entt::null;
        Tsukino::ECS::Entity m_message     = entt::null;
        Tsukino::ECS::Entity m_intro       = entt::null;    // 札を選ぶ前の案内（見出しのすぐ下）
    };

}    // namespace Tarot::UI
