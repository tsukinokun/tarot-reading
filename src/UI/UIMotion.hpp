//----------------------------------------------------------------------------
//! @file   UIMotion.hpp
//! @brief  常に動く UI（ゆっくりした浮き沈み・ホバーで持ち上がる・一文字ずつ現れる文字）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/System/ISystem.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <hlsl++.h>

#include <string>

namespace Tarot::UI {

    //! ゆっくり浮き沈みする UI です。周期・位相・振れ幅は 1 つずつ違う値にして、揃って動かないようにします。
    struct UIFloatComponent {
        hlslpp::float2 base      = hlslpp::float2(0.0f, 0.0f);    // 動かないときの左上
        float          amplitude = 2.5f;     // 上下の振れ幅（px）
        float          sway      = 1.0f;     // 左右の振れ幅（px）
        float          period    = 5.0f;     // 周期（秒）
        float          phase     = 0.0f;     // 位相（ラジアン）
        bool           hoverable = false;    // ホバーで持ち上げ、明るくするか（PointerTargetComponent が要る）
        float          hoverLift = 7.0f;     // 持ち上げる高さ（px）
        float          dim       = 0.86f;    // ホバーしていないときの明るさ（hoverable のときだけ使う）
        float          lift      = 0.0f;     // いまの持ち上がり具合（0〜1）
        float          time      = 0.0f;
    };

    //! 文字を一文字ずつ出します（FontComponent::text を書き換える）。
    struct TypewriterComponent {
        std::string full;             // 出し終えたときの文字（UTF-8）
        float       speed = 32.0f;    // 1 秒に出す文字数
        float       time  = 0.0f;     // 経過時間（負の間は待ち）
        size_t      shown = static_cast<size_t>(-1);
    };

    //! 浮き沈みを付けます。基準の位置はいまの Transform の位置です。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     entity    UI のエンティティ。
    //! @param  [in]     seed      周期・位相を決める種（要素ごとに違う値を渡す）。
    //! @param  [in]     hoverable ホバーで持ち上げるか。
    //! @param  [in]     amplitude 上下の振れ幅（px）。
    void AddFloat(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, int seed, bool hoverable = false, float amplitude = 2.5f);

    //! 浮き沈みの基準の位置を変えます（WorldToUI で札を追う名札など）。
    void SetFloatBase(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const hlslpp::float2& base);

    //! 文字を一文字ずつ出し始めます。
    //! @param  [in,out] scene  シーン。
    //! @param  [in]     entity 文字のエンティティ。
    //! @param  [in]     text   出す文字。
    //! @param  [in]     delay  出し始めるまでの待ち（秒）。
    //! @param  [in]     speed  1 秒に出す文字数。
    void Typewrite(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity, const std::string& text, float delay = 0.0f, float speed = 32.0f);

    //! UIFloatComponent と TypewriterComponent を動かすシステムを登録します（AddDefaultUISystems の後）。
    void AddUIMotionSystems(Tsukino::ECS::Scene& scene);

}    // namespace Tarot::UI
