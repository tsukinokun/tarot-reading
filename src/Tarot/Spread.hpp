//----------------------------------------------------------------------------
//! @file   Spread.hpp
//! @brief  スプレッド（札の並べ方）7 種類の定義
//----------------------------------------------------------------------------
#pragma once
#include <string>
#include <vector>

namespace Tarot {

    enum class SpreadId {
        OneOracle,
        ThreeCard,
        TwoChoice,
        Hexagram,
        Horseshoe,
        CelticCross,
        Horoscope,
        Count,
    };

    //! スプレッドの中の 1 か所です。
    struct SpreadPosition {
        const char* name;       // ポジション名（名札に書く）
        const char* hint;       // 何を読む場所か（結果パネルに添える）
        float       x;          // 卓の上の位置（m。+x 右、+z 奥）
        float       z;
        float       yaw;        // 向き（ラジアン）。わずかにずらして手で置いたように見せる
        bool        crossed;    // 横向きに重ねる札か（ケルト十字の 2 枚目）
    };

    //! スプレッドです。
    struct SpreadInfo {
        SpreadId                    id;
        const char*                 key;        // 起動引数・記録に使う名前（three など）
        const char*                 name;       // 日本語名
        const char*                 tagline;    // ひとこと
        std::vector<SpreadPosition> positions;  // 置く順
    };

    //! スプレッドを返します。
    const SpreadInfo& GetSpread(SpreadId id);

    //! key からスプレッドを探します。
    //! @param  [in]  key キー（one, three, twochoice, hexagram, horseshoe, celtic, horoscope）。
    //! @param  [out] id  見つかったスプレッド。
    //! @return 見つかれば true。
    bool FindSpread(const std::string& key, SpreadId& id);

}    // namespace Tarot
