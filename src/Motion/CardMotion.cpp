//----------------------------------------------------------------------------
//! @file   CardMotion.cpp
//! @brief  カードを目標姿勢へ滑らかに近づけるシステムの実装
//----------------------------------------------------------------------------
#include <Motion/CardMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Core/Math/Easing.hpp>

#include <algorithm>
#include <cmath>

namespace Tarot {

    namespace {
        constexpr float kShakeAngularSpeed = 55.0f;    // 震えの角速度（ラジアン毎秒）

        //----------------------------------------------------------------------------
        //! 近い側から回るように符号を揃えて slerp します。
        //----------------------------------------------------------------------------
        hlslpp::quaternion SlerpShortest(const hlslpp::quaternion& from, hlslpp::quaternion to, float t) {
            // q と -q は同じ回転なので、内積が負なら反転して近い側から回す
            const float dot = from.x * to.x + from.y * to.y + from.z * to.z + from.w * to.w;
            if(dot < 0.0f) {
                to = hlslpp::quaternion(-to.x, -to.y, -to.z, -to.w);
            }
            return hlslpp::normalize(hlslpp::slerp(from, to, t));
        }
    }    // namespace

    void StartFlight(CardMotionComponent& motion, float delay, float length, float arc, float landingPunch) {
        motion.flying          = true;
        motion.flightTime      = -delay;
        motion.flightLength    = length;
        motion.flightArc       = arc;
        motion.flightFrom      = motion.position;
        motion.flightFromRot   = motion.rotation;
        motion.flightFromScale = motion.scale;
        motion.landingPunch    = landingPunch;
    }

    void StartPunch(CardMotionComponent& motion, float amount, float length) {
        motion.punchTime   = length;
        motion.punchLength = length;
        motion.punchAmount = amount;
    }

    void StartShake(CardMotionComponent& motion, float amplitude, float length) {
        motion.shakeTime      = length;
        motion.shakeLength    = length;
        motion.shakeAmplitude = amplitude;
    }

    void CardMotionSystem::Update(Tsukino::ECS::Registry& registry, float deltaTime) {
        namespace Easing = Tsukino::Core::Math::Easing;

        registry.View<Tsukino::BuiltIn::ECS::TransformComponent, CardMotionComponent>().each(
            [deltaTime](auto, Tsukino::BuiltIn::ECS::TransformComponent& transform, CardMotionComponent& motion) {
                if(!motion.initialized) {
                    motion.position    = transform.position;
                    motion.rotation    = transform.rotation;
                    motion.scale       = transform.scale.x;
                    motion.initialized = true;
                }

                if(motion.flying) {
                    motion.flightTime += deltaTime;
                    const float progress = std::clamp(motion.flightTime / std::max(motion.flightLength, 0.001f), 0.0f, 1.0f);
                    if(motion.flightTime >= 0.0f) {
                        // 出だしは素早く、着地の直前で減速する
                        const float eased = Easing::Evaluate(Easing::EaseType::InOutCubic, progress);
                        motion.position   = hlslpp::lerp(motion.flightFrom, motion.targetPosition, hlslpp::float3(eased));
                        motion.position.y += motion.flightArc * 4.0f * progress * (1.0f - progress);
                        motion.rotation = SlerpShortest(motion.flightFromRot, motion.targetRotation, eased);
                        motion.scale    = motion.flightFromScale + (motion.targetScale - motion.flightFromScale) * eased;
                    }
                    if(progress >= 1.0f) {
                        motion.flying = false;
                        if(motion.landingPunch > 0.0f) {
                            StartPunch(motion, motion.landingPunch);
                        }
                    }
                } else {
                    // フレームレートに依存しないよう、補間率は 1 - exp(-速さ × 経過時間)
                    const float positionRate = 1.0f - std::exp(-motion.positionSharpness * deltaTime);
                    const float rotationRate = 1.0f - std::exp(-motion.rotationSharpness * deltaTime);
                    motion.position          = hlslpp::lerp(motion.position, motion.targetPosition, hlslpp::float3(positionRate));
                    motion.rotation          = SlerpShortest(motion.rotation, motion.targetRotation, rotationRate);
                    motion.scale += (motion.targetScale - motion.scale) * positionRate;
                }

                // 演出を重ねて Transform へ書き出す
                hlslpp::float3 position = motion.position;
                float          scale    = motion.scale;
                if(motion.shakeTime > 0.0f) {
                    motion.shakeTime  = std::max(0.0f, motion.shakeTime - deltaTime);
                    const float fade  = motion.shakeTime / std::max(motion.shakeLength, 0.001f);
                    const float phase = (motion.shakeLength - motion.shakeTime) * kShakeAngularSpeed;
                    position.x += std::sin(phase) * motion.shakeAmplitude * fade;
                }
                if(motion.punchTime > 0.0f) {
                    motion.punchTime     = std::max(0.0f, motion.punchTime - deltaTime);
                    const float progress = 1.0f - motion.punchTime / std::max(motion.punchLength, 0.001f);
                    scale += motion.punchAmount * Easing::Evaluate(Easing::EaseType::Punch, progress);
                }

                transform.position = position;
                transform.rotation = motion.rotation;
                transform.scale    = hlslpp::float3(scale, scale, scale);
                transform.dirty    = true;
            });
    }

}    // namespace Tarot
