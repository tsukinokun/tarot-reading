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
    };

    //! 卓・カメラ・灯りを置きます。
    //! @param  [in,out] scene シーン。
    //! @return カメラのエンティティ。
    Tsukino::ECS::Entity CreateTableSet(Tsukino::ECS::Scene& scene);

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
