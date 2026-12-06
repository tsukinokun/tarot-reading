//----------------------------------------------------------------------------
//! @file   CameraRig.hpp
//! @brief  卓を見下ろすカメラの寄り引き（札の範囲が画面に収まる距離へ滑らかに動く）
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/System/ISystem.hpp>

#include <hlsl++.h>

namespace Tarot {

    //! 卓のカメラの注視点と距離です。目標を書き換えると CameraRigSystem が指数追従で寄せます。
    struct CameraRigComponent {
        hlslpp::float3 targetFocus    = hlslpp::float3(0.0f, 0.0f, 0.0f);    // 目標の注視点（卓の上）
        float          targetDistance = 5.0f;                                // 目標の距離（m）
        float          pitch          = 0.96f;                               // 見下ろす角度（ラジアン。CameraRigSystem が調整値から毎フレーム入れる）
        float          sharpness      = 3.5f;                                // 追従の速さ（同上）

        hlslpp::float3 focus       = hlslpp::float3(0.0f, 0.0f, 0.0f);    // いまの注視点
        float          distance    = 5.0f;                                // いまの距離
        bool           initialized = false;
        float          time        = 0.0f;    // 漂い（ごく小さな揺れ）の時間
        float          zoomPunch   = 0.0f;    // 一瞬寄る量（距離に対する割合。大アルカナの演出。時間で 0 へ戻る）
    };

    //! 卓の上の範囲を、画面の左から leftShare の幅に収めるように目標を決めます。
    //! @param  [in,out] rig       カメラ。
    //! @param  [in]     center    範囲の中心（x, z）。
    //! @param  [in]     size      範囲の大きさ（x, z）。
    //! @param  [in]     leftShare 範囲を置く画面の左側の割合（右に結果パネルの場所を空ける。1 なら全幅）。
    //! @param  [in]     fill      その中で範囲が占める割合。
    void FrameRegion(CameraRigComponent& rig, const hlslpp::float2& center, const hlslpp::float2& size, float leftShare = 0.64f, float fill = 0.9f);

    //! カメラの位置（目)を返します。
    //! @param  [in] focus    注視点。
    //! @param  [in] distance 距離。
    //! @param  [in] pitch    見下ろす角度。
    //! @return カメラの位置。
    hlslpp::float3 RigEye(const hlslpp::float3& focus, float distance, float pitch);

    //! CameraRigComponent を持つカメラを目標へ近づけ、Transform と注視点を書き出します。Transform より前に登録します。
    class CameraRigSystem : public Tsukino::ECS::ISystem {
    public:
        void Update(Tsukino::ECS::Registry& registry, float deltaTime) override;
    };

}    // namespace Tarot
