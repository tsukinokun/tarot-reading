//----------------------------------------------------------------------------
//! @file   Tuning.hpp
//! @brief  見せ方の調整値（Assets/Data/Tuning.json。Debug ビルドでは保存し直すとその場で読み直す）
//! @detail 書かれていない項目は下の既定値のまま。値は毎フレーム Tuning() から読むので、
//!         飛ぶ時間・浮かせる高さなどは保存した直後の動きから変わる（卓の大きさなど作るときだけ使う値は次の画面から）。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/IO/CerealOptional.hpp>

namespace Tarot {

    //! 放物線の飛ばし方です。
    struct FlightSpec {
        float seconds = 0.5f;    // 所要時間（秒）
        float arc     = 0.3f;    // 弧の高さ（m）
        float punch   = 0.0f;    // 着地で弾ませる量（0 なら弾ませない）
    };

    //! 見せ方の調整値です。
    struct TarotTuning {
        // 配る・めくる・手に取る
        float      dealStart    = 0.35f;    // 画面が開いてから配り始めるまで（秒）
        float      dealInterval = 0.2f;     // 1 枚ずつの間隔（秒）
        FlightSpec deal{0.55f, 0.45f, 0.06f};
        FlightSpec flip{0.55f, 0.42f, 0.08f};
        FlightSpec focus{0.45f, 0.18f, 0.0f};
        FlightSpec unfocus{0.45f, 0.22f, 0.04f};
        float      hoverLift  = 0.08f;    // カーソルが重なった札を浮かせる高さ（m）
        float      hoverScale = 1.05f;    // そのときの拡大率

        // 札の上の名札（カメラの距離で大きさを変える）
        float tagScaleBase = 2.5f;     // 名札の倍率 = tagScaleBase / カメラの距離
        float tagScaleMin  = 0.42f;
        float tagScaleMax  = 0.6f;

        // カメラ
        float cameraPitch     = 0.96f;    // 見下ろす角度（ラジアン）
        float cameraSharpness = 3.5f;     // 寄り引きの追従の速さ
        float frameLeftShare  = 0.6f;     // 札を置く画面の左側の割合（右は結果の紙）
        float frameFill       = 0.9f;     // その中で札の範囲が占める割合
        float minDistance     = 2.6f;     // 寄りすぎない距離（m）

        // 手に取った札
        float focusDepth   = 1.75f;     // カメラからの距離（m）
        float focusScreenX = -0.36f;    // 画面の横位置（-1 左端〜1 右端）
    };

    template <class Archive>
    void load(Archive& archive, FlightSpec& f) {
        Tsukino::IO::LoadOptional(archive, "seconds", f.seconds);
        Tsukino::IO::LoadOptional(archive, "arc", f.arc);
        Tsukino::IO::LoadOptional(archive, "punch", f.punch);
    }

#define TAROT_LOAD(name) Tsukino::IO::LoadOptional(archive, #name, t.name)
    template <class Archive>
    void load(Archive& archive, TarotTuning& t) {
        TAROT_LOAD(dealStart);
        TAROT_LOAD(dealInterval);
        TAROT_LOAD(deal);
        TAROT_LOAD(flip);
        TAROT_LOAD(focus);
        TAROT_LOAD(unfocus);
        TAROT_LOAD(hoverLift);
        TAROT_LOAD(hoverScale);
        TAROT_LOAD(tagScaleBase);
        TAROT_LOAD(tagScaleMin);
        TAROT_LOAD(tagScaleMax);
        TAROT_LOAD(cameraPitch);
        TAROT_LOAD(cameraSharpness);
        TAROT_LOAD(frameLeftShare);
        TAROT_LOAD(frameFill);
        TAROT_LOAD(minDistance);
        TAROT_LOAD(focusDepth);
        TAROT_LOAD(focusScreenX);
    }
#undef TAROT_LOAD

    //! 今の調整値を返します（初めて呼んだときに読み、Debug ビルドではファイルを見張る）。
    const TarotTuning& Tuning();

}    // namespace Tarot
