//----------------------------------------------------------------------------
//! @file   Effects.hpp
//! @brief  演出（めくる瞬間の光・大アルカナの光の柱・蝋燭のゆらぎと漂う火の粉・UI のきらめきと弾ける粒）
//! @detail 強さは設定（EffectsLevel）で変わる。Off ならどれも出さない。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <hlsl++.h>

namespace Tarot::Fx {

    //! 卓の画面の演出を用意します（粒子・ブルーム・漂う火の粉・蝋燭の点光源と、それらを動かすシステム）。
    //! CreateTableSet から呼ばれます。
    //! @param  [in,out] scene  シーン。
    //! @param  [in]     camera カメラ（ブルームを付ける）。
    void SetupTable(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera);

    //! UI の演出のシステムを登録します（きらめき・弾ける粒）。AddDefaultUISystems の後に呼びます。
    void SetupUI(Tsukino::ECS::Scene& scene);

    //! 札が返り切った瞬間の光（金の火花と、表がふわっと光る）。
    //! @param  [in,out] scene    シーン。
    //! @param  [in]     card     札（TableCardComponent を持つ親）。
    //! @param  [in]     position 札の位置。
    //! @param  [in]     major    大アルカナなら強い演出（光の柱・昇る星屑・カメラの寄り）に替える。
    //! @param  [in]     camera   カメラ（大アルカナのときに寄せる）。
    void CardRevealed(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity card, const hlslpp::float3& position, bool major, Tsukino::ECS::Entity camera);

    //! UI の紙や札に、ときどき光の帯を流します（紙の外にははみ出さない）。
    //! @param  [in,out] scene  シーン。
    //! @param  [in]     target 紙や札のエンティティ（UIRectComponent を持つ）。
    //! @param  [in]     seed   間隔のばらつきの種。
    //! @param  [in]     once   true なら今すぐ 1 回だけ流す（大アルカナのカード名など）。
    void AddGlint(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity target, int seed, bool once = false);

    //! 撮影用：UI の光の帯をすべて真ん中で止め、明るいまま見せます（起動引数 --glint-hold）。
    void SetGlintHold(bool hold);

    //! UI を押した点から金の小さな粒を弾けさせます。
    //! @param  [in,out] scene    シーン。
    //! @param  [in]     uiPoint  UI の座標（1280×720）。
    void UIBurst(Tsukino::ECS::Scene& scene, const hlslpp::float2& uiPoint);

    //! マウスの位置を UI の座標で返します。
    hlslpp::float2 MouseUI(Tsukino::ECS::Scene& scene);

}    // namespace Tarot::Fx
