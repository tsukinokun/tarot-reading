//----------------------------------------------------------------------------
//! @file   CardMotion.hpp
//! @brief  カードの目標姿勢と動きの演出（ChronoSort の CardMotion と同じ方式）
//! @detail カードを動かすときは「目標の姿勢」を書き換えるだけにして、実際の移動は
//!         CardMotionSystem が滑らかに行う。放物線で飛ばす・震わせる・弾ませる演出も
//!         ここに積んでおけば、目標への追従と重ねて再生される。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/System/ISystem.hpp>

#include <hlsl++.h>

namespace Tarot {

    //! カードの目標姿勢と、再生中の演出です。
    struct CardMotionComponent {
        // 目標
        hlslpp::float3     targetPosition    = hlslpp::float3(0.0f, 0.0f, 0.0f);    // 目標位置
        hlslpp::quaternion targetRotation    = hlslpp::quaternion::identity();      // 目標の向き
        float              targetScale       = 1.0f;     // 目標の拡大率
        float              positionSharpness = 14.0f;    // 位置の追従の速さ（大きいほど速い）
        float              rotationSharpness = 10.0f;    // 回転の追従の速さ（大きいほど速い）

        // 現在の姿勢（演出を重ねる前の値。CardMotionSystem が管理する）
        hlslpp::float3     position    = hlslpp::float3(0.0f, 0.0f, 0.0f);
        hlslpp::quaternion rotation    = hlslpp::quaternion::identity();
        float              scale       = 1.0f;
        bool               initialized = false;    // 現在の姿勢を Transform から取り込んだか

        // 放物線の移動（飛行中は目標への追従より優先する）
        bool               flying          = false;
        float              flightTime      = 0.0f;    // 経過時間（負の間は待ち）
        float              flightLength    = 0.4f;    // 所要時間（秒）
        float              flightArc       = 0.3f;    // 弧の高さ（m）
        hlslpp::float3     flightFrom      = hlslpp::float3(0.0f, 0.0f, 0.0f);
        hlslpp::quaternion flightFromRot   = hlslpp::quaternion::identity();
        float              flightFromScale = 1.0f;
        float              landingPunch    = 0.0f;    // 着地したときに弾ませる量（0 なら弾ませない）

        // 震え
        float shakeTime      = 0.0f;    // 残り時間（秒）
        float shakeLength    = 0.0f;    // 全体の長さ（秒）
        float shakeAmplitude = 0.0f;    // 振れ幅（m）

        // 弾み（置いたときなど）
        float punchTime   = 0.0f;    // 残り時間（秒）
        float punchLength = 0.0f;    // 全体の長さ（秒）
        float punchAmount = 0.0f;    // 拡大率に足す最大の量
    };

    //! 今の姿勢から目標へ、放物線で飛ばします。
    //! @param  [in,out] motion       動き。
    //! @param  [in]     delay        飛び立つまでの待ち時間（秒）。
    //! @param  [in]     length       所要時間（秒）。
    //! @param  [in]     arc          弧の高さ（m）。
    //! @param  [in]     landingPunch 着地したときに弾ませる量。
    void StartFlight(CardMotionComponent& motion, float delay, float length, float arc, float landingPunch = 0.0f);

    //! 弾ませます。
    //! @param  [in,out] motion 動き。
    //! @param  [in]     amount 拡大率に足す最大の量。
    //! @param  [in]     length 長さ（秒）。
    void StartPunch(CardMotionComponent& motion, float amount, float length = 0.35f);

    //! 震わせます。
    //! @param  [in,out] motion    動き。
    //! @param  [in]     amplitude 振れ幅（m）。
    //! @param  [in]     length    長さ（秒）。
    void StartShake(CardMotionComponent& motion, float amplitude, float length = 0.3f);

    //! CardMotionComponent の目標へ、Transform を指数補間で近づけます。
    //! フレームレートに依存しないよう、補間率は 1 - exp(-速さ × 経過時間) で求めます。
    //! Transform より前（優先度 -1）に登録します。
    class CardMotionSystem : public Tsukino::ECS::ISystem {
    public:
        //! カードの Transform を目標へ近づけます。
        //! @param  [in,out] registry  レジストリ。
        //! @param  [in]     deltaTime 経過時間（秒）。
        void Update(Tsukino::ECS::Registry& registry, float deltaTime) override;
    };

}    // namespace Tarot
