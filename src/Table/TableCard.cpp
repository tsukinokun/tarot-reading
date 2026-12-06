//----------------------------------------------------------------------------
//! @file   TableCard.cpp
//! @brief  卓の上のカードと、卓・灯り・カメラの用意、マウスでの選択の実装
//----------------------------------------------------------------------------
#include <Table/TableCard.hpp>

#include <Effects/Effects.hpp>
#include <Game/Tuning.hpp>
#include <Motion/CardMotion.hpp>
#include <Table/CameraRig.hpp>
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
#include <Tsukino/Renderer/Renderer.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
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

        constexpr float kTableTile   = 3.0f;    // 卓のビロードの板 1 枚の大きさ（m）。絵が伸びないよう敷き詰める
        constexpr int   kTableTiles  = 9;       // 縦横の枚数（27 m 四方）
    }    // namespace

    hlslpp::quaternion Compose(const hlslpp::quaternion& a, const hlslpp::quaternion& b) {
            const float ax = a.x, ay = a.y, az = a.z, aw = a.w;
            const float bx = b.x, by = b.y, bz = b.z, bw = b.w;
            return hlslpp::quaternion(aw * bx + ax * bw + ay * bz - az * by,
                                      aw * by - ax * bz + ay * bw + az * bx,
                                      aw * bz + ax * by - ay * bx + az * bw,
                                      aw * bw - ax * bx - ay * by - az * bz);
    }

    Tsukino::ECS::Entity CreateTableSet(Tsukino::ECS::Scene& scene) {
        scene.AddSystem(std::make_shared<CardMotionSystem>(), -1);    // Transform（0）より前
        scene.AddSystem(std::make_shared<CameraRigSystem>(), -1);

        auto  camera = AddCamera(scene, hlslpp::float3(0.0f, 4.6f, -3.4f), hlslpp::float3(0.0f, 0.0f, 0.2f));
        scene.GetRegistry().AddComponent<CameraRigComponent>(camera);
        auto  light  = AddDirectionalLight(scene, hlslpp::float3(0.0f, -0.82f, 0.57f), 2.2f);    // 視線と同じ向き（手に取った札の影が札の真後ろに隠れる）
        auto& lc     = scene.GetRegistry().GetComponent<DirectionalLightComponent>(light);
        lc.color     = hlslpp::float3(1.0f, 0.78f, 0.52f);    // 蝋燭の琥珀色

        // 卓。どこを見ても端が見えないよう広く敷き、さらに外側をごく暗い大きな板で塞ぐ
        const float half = kTableTile * kTableTiles * 0.5f;
        for(int z = 0; z < kTableTiles; ++z) {
            for(int x = 0; x < kTableTiles; ++x) {
                const hlslpp::float3 position(-half + kTableTile * (x + 0.5f), 0.0f, -half + kTableTile * (z + 0.5f) + 2.0f);
                CreatePlane(scene, "Assets/Materials/Table.tmat", position, hlslpp::float3(kTableTile, 1, kTableTile));
            }
        }
        CreatePlane(scene, "Assets/Materials/TableFar.tmat", hlslpp::float3(0, -0.01f, 0), hlslpp::float3(400, 1, 400));
        GetEngineContext(scene).renderer->SetClearColor(0.004f, 0.003f, 0.006f, 1.0f);
        Fx::SetupTable(scene, camera);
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
        // 作った直後に StartFlight しても、出発の姿勢が既定値（表向き）にならないよう今の姿勢を入れておく
        motion.position    = position;
        motion.rotation    = t.rotation;
        motion.scale       = 1.0f;
        motion.initialized = true;

        // 表は上向き、裏は Z 軸で 180° 回して下向き
        const hlslpp::float3 size(kCardWidth, 1.0f, kCardHeight);
        auto face = CreatePlane(scene, FaceMaterialPath(AllCards()[cardIndex]), hlslpp::float3(0, kFaceGap, 0), size);
        auto back = CreatePlane(scene, kBackMaterialPath, hlslpp::float3(0, -kFaceGap, 0), size);
        registry.GetComponent<TableCardComponent>(card).face = face;
        auto& bt  = registry.GetComponent<TransformComponent>(back);
        bt.rotation = hlslpp::quaternion::rotation_z(std::numbers::pi_v<float>);
        registry.GetComponent<TransformComponent>(face).parent = card;
        bt.parent                                              = card;
        return card;
    }

    void FocusPose(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, bool reversed, hlslpp::float3& position, hlslpp::quaternion& rotation) {
        const auto&          rig     = scene.GetRegistry().GetComponent<CameraRigComponent>(camera);
        const hlslpp::float3 eye     = RigEye(rig.targetFocus, rig.targetDistance, rig.pitch);
        const hlslpp::float3 forward = hlslpp::float3(0.0f, -std::sin(rig.pitch), std::cos(rig.pitch));
        const float          tanX    = 0.41421356f * 16.0f / 9.0f;
        const float          depth   = Tuning().focusDepth;
        position = eye + forward * depth + hlslpp::float3(Tuning().focusScreenX * tanX * depth, 0.0f, 0.0f);
        // 表をカメラへ向ける（卓に寝た状態から X 軸で起こす）。ほんの少し傾けて手で掲げた感じにする
        const float pi = std::numbers::pi_v<float>;
        rotation       = Compose(hlslpp::quaternion::rotation_x(rig.pitch - pi * 0.5f),
                                 hlslpp::quaternion::rotation_y((reversed ? pi : 0.0f) + 0.06f));
    }

    bool WorldToUI(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const hlslpp::float3& world, hlslpp::float2& ui) {
        auto&                context = GetEngineContext(scene);
        const hlslpp::float2 size(static_cast<float>(context.window->GetWidth()), static_cast<float>(context.window->GetHeight()));
        hlslpp::float2       screen;
        if(!CameraUtility::WorldToScreenPoint(scene.GetRegistry().GetComponent<CameraComponent>(camera), world, size, screen)) {
            return false;
        }
        ui = hlslpp::float2(float(screen.x) * 1280.0f / float(size.x), float(screen.y) * 720.0f / float(size.y));
        return true;
    }

    void FrameCards(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const hlslpp::float2& minXZ, const hlslpp::float2& maxXZ,
                    float leftShare) {
        // 札の中心の範囲に札の大きさ（横向きの札も考えて高さ側）を足す
        const hlslpp::float2 margin(kCardHeight * 1.2f, kCardHeight * 1.55f);    // 縦は名札の分も
        // 手前（画面の下）は透視で大きく見えるので、中心を少し手前へ寄せる
        FrameRegion(scene.GetRegistry().GetComponent<CameraRigComponent>(camera), (minXZ + maxXZ) * 0.5f - hlslpp::float2(0.0f, 0.12f * float(maxXZ.y - minXZ.y)),
                    (maxXZ - minXZ) + margin, leftShare, Tuning().frameFill);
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
