//----------------------------------------------------------------------------
//! @file   TableCard.hpp
//! @brief  卓の上のカード（表と裏の板 2 枚）と、卓・灯り・カメラの用意、マウスでの選択
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <hlsl++.h>

namespace Tarot {

    constexpr float kCardWidth  = 0.62f;    // カードの幅（m）。絵の縦横比 600:1036 に合わせる
    constexpr float kCardHeight = 1.07f;    // カードの高さ（m）

    //! 卓の上のカードの状態です。見た目の動きは CardMotionComponent が受け持ちます。
    struct TableCardComponent {
        int   cardIndex = 0;        // AllCards() の添字
        bool  reversed  = false;    // 逆位置か
        bool  faceUp    = false;    // 表を向いているか
        float yaw       = 0.0f;     // 卓の上での向き（ラジアン。逆位置の 180° は含まない）
        bool  hovered   = false;    // カーソルが重なっているか
        Tsukino::ECS::Entity face = entt::null;    // 表の板（めくった瞬間に光らせる）
    };

    //! 卓・カメラ（CameraRigComponent 付き）・灯りを置き、カードとカメラを動かすシステムを登録します。
    //! AddDefaultSystems / AddDefaultUISystems の後に呼びます。
    //! @param  [in,out] scene シーン。
    //! @return カメラのエンティティ。
    Tsukino::ECS::Entity CreateTableSet(Tsukino::ECS::Scene& scene);

    //! b で回してから a で回す合成（ハミルトン積 a * b）です。
    hlslpp::quaternion Compose(const hlslpp::quaternion& a, const hlslpp::quaternion& b);

    //! カードをカメラの手前に掲げたときの位置と向きを求めます（画面の左寄りに大きく見える）。
    //! @param  [in,out] scene    シーン。
    //! @param  [in]     camera   カメラ（CameraRigComponent 付き）。
    //! @param  [in]     reversed 逆位置か。
    //! @param  [out]    position 位置。
    //! @param  [out]    rotation 向き。
    void FocusPose(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, bool reversed, hlslpp::float3& position, hlslpp::quaternion& rotation);

    //! 卓の上の点を、UI の座標（1280×720）に写します。
    //! @param  [in,out] scene  シーン。
    //! @param  [in]     camera カメラ。
    //! @param  [in]     world  卓の上の点。
    //! @param  [out]    ui     UI の座標。
    //! @return カメラの前にあれば true。
    bool WorldToUI(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const hlslpp::float3& world, hlslpp::float2& ui);

    //! 札の範囲（位置の一覧）にカメラを合わせます。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     camera    カメラ。
    //! @param  [in]     minXZ     範囲の最小（x, z。札の中心）。
    //! @param  [in]     maxXZ     範囲の最大（x, z。札の中心）。
    //! @param  [in]     leftShare 範囲を置く画面の左側の割合。
    void FrameCards(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const hlslpp::float2& minXZ, const hlslpp::float2& maxXZ,
                    float leftShare = 0.64f);

    //! カードを 1 枚置きます（親 + 表の板 + 裏の板）。動きは CardMotionComponent の目標で与えます。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     cardIndex AllCards() の添字。
    //! @param  [in]     reversed  逆位置か。
    //! @param  [in]     position  最初の位置。
    //! @param  [in]     yaw       卓の上での向き（ラジアン）。
    //! @param  [in]     faceUp    表を向けて置くか。
    //! @return カード（親）のエンティティ。
    Tsukino::ECS::Entity CreateTableCard(Tsukino::ECS::Scene& scene, int cardIndex, bool reversed, const hlslpp::float3& position, float yaw,
                                         bool faceUp);

    //! カードの向きを求めます。
    //! @param  [in] yaw      卓の上での向き（ラジアン）。
    //! @param  [in] reversed 逆位置か（表を向いたときに上下が逆になる）。
    //! @param  [in] faceUp   表を向いているか。
    //! @return 向き。
    hlslpp::quaternion CardRotation(float yaw, bool reversed, bool faceUp);

    //! マウスが指しているカードを返します（重なっていれば手前＝高い方）。
    //! @param  [in,out] scene  シーン。
    //! @param  [in]     camera カメラのエンティティ。
    //! @return カードのエンティティ。無ければ entt::null。
    Tsukino::ECS::Entity PickTableCard(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera);

}    // namespace Tarot
