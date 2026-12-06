//----------------------------------------------------------------------------
//! @file   TableCard.cpp
//! @brief  卓の上のカードと、卓・灯り・カメラの用意、マウスでの選択の実装
//----------------------------------------------------------------------------
#include <Table/TableCard.hpp>

#include <Motion/CardMotion.hpp>
#include <Tarot/CardData.hpp>

#include <Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/DirectionalLightComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/ModelComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Window.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <limits>
#include <numbers>
#include <string>

namespace Tarot {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        constexpr float kFaceGap = 0.003f;    // 表と裏の板の間（親の中心から上下へ）

        //! 板を置いてマテリアルを差し替えます。
        Tsukino::ECS::Entity CreatePlane(Tsukino::ECS::Scene& scene, const std::string& material, const hlslpp::float3& position,
                                         const hlslpp::float3& scale) {
            auto e = CreatePrimitive(scene, PrimitiveShape::Plane, position, scale);
            scene.GetRegistry().GetComponent<ModelComponent>(e).materials.assign(1, Tsukino::Asset::AssetRef(LoadAsset(scene, material)));
            return e;
        }

        //! b で回してから a で回す合成（ハミルトン積 a * b）です。
        hlslpp::quaternion Compose(const hlslpp::quaternion& a, const hlslpp::quaternion& b) {
            const float ax = a.x, ay = a.y, az = a.z, aw = a.w;
            const float bx = b.x, by = b.y, bz = b.z, bw = b.w;
            return hlslpp::quaternion(aw * bx + ax * bw + ay * bz - az * by,
                                      aw * by - ax * bz + ay * bw + az * bx,
                                      aw * bz + ax * by - ay * bx + az * bw,
                                      aw * bw - ax * bx - ay * by - az * bz);
        }
    }    // namespace

    Tsukino::ECS::Entity CreateTableSet(Tsukino::ECS::Scene& scene) {
        auto  camera = AddCamera(scene, hlslpp::float3(0.0f, 4.6f, -3.4f), hlslpp::float3(0.0f, 0.0f, 0.2f));
        auto  light  = AddDirectionalLight(scene, hlslpp::float3(0.35f, -1.0f, 0.5f), 2.2f);
        auto& lc     = scene.GetRegistry().GetComponent<DirectionalLightComponent>(light);
        lc.color     = hlslpp::float3(1.0f, 0.78f, 0.52f);    // 蝋燭の琥珀色
        CreatePlane(scene, "Assets/Materials/Table.tmat", hlslpp::float3(0, 0, 0), hlslpp::float3(12, 1, 8));
        return camera;
    }

    hlslpp::quaternion CardRotation(float yaw, bool reversed, bool faceUp) {
        const float pi = std::numbers::pi_v<float>;
        // 逆位置は卓の上で 180° 回す。伏せるときはカードの縦の軸で裏返す（めくると横に返る）
        auto rotation = hlslpp::quaternion::rotation_y(yaw + (reversed ? pi : 0.0f));
        if(!faceUp) {
            rotation = Compose(rotation, hlslpp::quaternion::rotation_z(pi));
        }
        return rotation;
    }

    Tsukino::ECS::Entity CreateTableCard(Tsukino::ECS::Scene& scene, int cardIndex, bool reversed, const hlslpp::float3& position, float yaw,
                                         bool faceUp) {
        auto& registry = scene.GetRegistry();
        auto  card     = scene.CreateEntity();
        auto& t        = registry.AddComponent<TransformComponent>(card);
        t.position     = position;
        t.rotation     = CardRotation(yaw, reversed, faceUp);
        t.scale        = hlslpp::float3(1, 1, 1);
        t.dirty        = true;

        auto& state     = registry.AddComponent<TableCardComponent>(card);
        state.cardIndex = cardIndex;
        state.reversed  = reversed;
        state.faceUp    = faceUp;
        state.yaw       = yaw;

        auto& motion          = registry.AddComponent<CardMotionComponent>(card);
        motion.targetPosition = position;
        motion.targetRotation = t.rotation;

        // 表は上向き、裏は Z 軸で 180° 回して下向き
        const hlslpp::float3 size(kCardWidth, 1.0f, kCardHeight);
        auto face = CreatePlane(scene, FaceMaterialPath(AllCards()[cardIndex]), hlslpp::float3(0, kFaceGap, 0), size);
        auto back = CreatePlane(scene, kBackMaterialPath, hlslpp::float3(0, -kFaceGap, 0), size);
        auto& bt  = registry.GetComponent<TransformComponent>(back);
        bt.rotation = hlslpp::quaternion::rotation_z(std::numbers::pi_v<float>);
        registry.GetComponent<TransformComponent>(face).parent = card;
        bt.parent                                              = card;
        return card;
    }

    Tsukino::ECS::Entity PickTableCard(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera) {
        auto& registry = scene.GetRegistry();
        auto& context  = GetEngineContext(scene);
        int   x = 0, y = 0;
        context.inputSystem->GetMousePosition(&x, &y);
        const hlslpp::float2 size(static_cast<float>(context.window->GetWidth()), static_cast<float>(context.window->GetHeight()));
        const auto           ray = CameraUtility::ScreenPointToRay(registry.GetComponent<CameraComponent>(camera),
                                                                   hlslpp::float2(static_cast<float>(x), static_cast<float>(y)), size);

        Tsukino::ECS::Entity best         = entt::null;
        float                bestDistance = std::numeric_limits<float>::max();
        for(auto e : registry.View<TransformComponent, TableCardComponent>()) {
            const auto&    t        = registry.GetComponent<TransformComponent>(e);
            float          distance = 0.0f;
            hlslpp::float2 uv;
            if(CameraUtility::IntersectRect(ray, t.worldMatrix, hlslpp::float3(1, 0, 0), hlslpp::float3(0, 0, 1),
                                            hlslpp::float2(kCardWidth, kCardHeight), distance, uv) &&
               distance < bestDistance) {
                best         = e;
                bestDistance = distance;
            }
        }
        return best;
    }

}    // namespace Tarot
