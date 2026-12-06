//----------------------------------------------------------------------------
//! @file   CameraRig.cpp
//! @brief  卓を見下ろすカメラの寄り引きの実装
//----------------------------------------------------------------------------
#include <Game/Options.hpp>
#include <Table/CameraRig.hpp>

#include <Game/Tuning.hpp>

#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>

#include <algorithm>
#include <cmath>

namespace Tarot {

    namespace {
        constexpr float kTanHalfFovY = 0.41421356f;                   // tan(45° / 2)
        constexpr float kAspect      = 16.0f / 9.0f;
        constexpr float kTanHalfFovX = kTanHalfFovY * kAspect;
    }    // namespace

    void FrameRegion(CameraRigComponent& rig, const hlslpp::float2& center, const hlslpp::float2& size, float leftShare, float fill) {
        rig.pitch = Tuning().cameraPitch;
        // 横: 範囲の幅が「画面の幅 × leftShare × fill」になる距離
        const float byWidth = float(size.x) / (2.0f * kTanHalfFovX * leftShare * fill);
        // 縦: 斜めに見るので奥行きは sin(pitch) 倍に縮んで見える
        const float byDepth  = float(size.y) * std::sin(rig.pitch) / (2.0f * kTanHalfFovY * fill);
        rig.targetDistance   = std::max({byWidth, byDepth, Tuning().minDistance});    // 1 枚だけのときも寄りすぎない
        // 範囲の中心を画面の左 leftShare の中央に置くため、注視点を右へずらす
        const float visibleW = 2.0f * kTanHalfFovX * rig.targetDistance;
        rig.targetFocus      = hlslpp::float3(float(center.x) + (0.5f - leftShare * 0.5f) * visibleW, 0.0f, float(center.y));
    }

    hlslpp::float3 RigEye(const hlslpp::float3& focus, float distance, float pitch) {
        return focus + hlslpp::float3(0.0f, std::sin(pitch), -std::cos(pitch)) * distance;
    }

    void CameraRigSystem::Update(Tsukino::ECS::Registry& registry, float deltaTime) {
        using namespace Tsukino::BuiltIn::ECS;
        registry.View<TransformComponent, CameraComponent, CameraRigComponent>().each(
            [deltaTime](auto, TransformComponent& transform, CameraComponent& camera, CameraRigComponent& rig) {
                if(!rig.initialized) {
                    rig.focus       = rig.targetFocus;
                    rig.distance    = rig.targetDistance;
                    rig.initialized = true;
                }
                // 調整値の見張りで変わった角度・速さをすぐ使う
                rig.pitch        = Tuning().cameraPitch;
                rig.sharpness    = Tuning().cameraSharpness;
                const float rate = 1.0f - std::exp(-rig.sharpness * deltaTime);
                rig.focus        = hlslpp::lerp(rig.focus, rig.targetFocus, hlslpp::float3(rate));
                rig.distance += (rig.targetDistance - rig.distance) * rate;
                rig.zoomPunch *= std::exp(-2.2f * deltaTime);

                // 息をするようなごく小さな漂い（周期のそろわない sin を重ねる）
                rig.time += deltaTime;
                const hlslpp::float3 drift(0.012f * std::sin(rig.time * 0.37f) + 0.006f * std::sin(rig.time * 0.91f),
                                           0.008f * std::sin(rig.time * 0.53f), 0.010f * std::sin(rig.time * 0.29f + 1.3f));

                const float driftScale = CurrentOptions().cameraDrift ? 0.3f : 0.0f;    // 設定で切れる
                transform.position  = RigEye(rig.focus, rig.distance * (1.0f - rig.zoomPunch), rig.pitch) + drift * rig.distance * driftScale;
                transform.dirty     = true;
                camera.useLookAt    = true;
                camera.lookAtTarget = rig.focus;
                camera.dirty        = true;
            });
    }

}    // namespace Tarot
