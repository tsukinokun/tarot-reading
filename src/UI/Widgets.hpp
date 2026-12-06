//----------------------------------------------------------------------------
//! @file   Widgets.hpp
//! @brief  設定の画面の部品（小さな札を並べた選択肢と、墨の線の上を封蝋が滑るスライダー）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <hlsl++.h>

#include <string>
#include <vector>

namespace Tarot::UI {

    //! 小さな札を横に並べ、選んだ札を明るく浮かせる選択肢です。
    class ChoiceRow {
    public:
        //! @param  [in,out] scene    シーン。
        //! @param  [in]     parent   親（紙）。
        //! @param  [in]     topLeft  一枚目の札の左上（親の左上から）。
        //! @param  [in]     labels   札に書く文字。
        //! @param  [in]     selected 選んでいる札。
        //! @param  [in]     seed     ゆれ方の種。
        void Create(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity parent, const hlslpp::float2& topLeft, const std::vector<std::string>& labels,
                    int selected, int seed);

        //! クリックを調べます。
        //! @return 選び直されたら true。
        bool Update(Tsukino::ECS::Scene& scene);

        int Selected() const { return m_selected; }

    private:
        void Highlight(Tsukino::ECS::Scene& scene);

        std::vector<Tsukino::ECS::Entity> m_chips;
        std::vector<Tsukino::ECS::Entity> m_labels;
        int                               m_selected = 0;
    };

    //! 墨の線の上を封蝋の粒が滑るスライダーです（線のどこを押しても、つまんで動かしても値が変わる）。
    class Slider {
    public:
        //! @param  [in,out] scene   シーン。
        //! @param  [in]     parent  親（紙）。
        //! @param  [in]     topLeft 線の左端（親の左上から）。
        //! @param  [in]     width   線の長さ。
        //! @param  [in]     value   値（0〜1）。
        void Create(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity parent, const hlslpp::float2& topLeft, float width, float value);

        //! マウスを調べて値を動かします。
        //! @param  [out] released 動かし終えたフレームなら true（保存の合図）。
        //! @return 値が変わったら true。
        bool Update(Tsukino::ECS::Scene& scene, bool& released);

        float Value() const { return m_value; }

    private:
        void Place(Tsukino::ECS::Scene& scene);

        Tsukino::ECS::Entity m_parent = entt::null;
        Tsukino::ECS::Entity m_fill   = entt::null;
        Tsukino::ECS::Entity m_knob   = entt::null;
        Tsukino::ECS::Entity m_label  = entt::null;
        hlslpp::float2       m_origin = hlslpp::float2(0, 0);    // 線の左端（親の左上から）
        float                m_width  = 300.0f;
        float                m_value  = 0.5f;
        bool                 m_drag   = false;
    };

}    // namespace Tarot::UI
