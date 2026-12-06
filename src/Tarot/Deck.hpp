//----------------------------------------------------------------------------
//! @file   Deck.hpp
//! @brief  78 枚の山札（シャッフル・ドロー・正逆の抽選）
//----------------------------------------------------------------------------
#pragma once
#include <Tarot/CardData.hpp>

#include <cstdint>
#include <random>
#include <vector>

namespace Tarot {

    //! 引いた 1 枚です。
    struct DrawnCard {
        int  index    = 0;        // AllCards() の添字
        bool reversed = false;    // 逆位置か
    };

    //! 78 枚の山札です。引いたカードは戻さず、Shuffle で 78 枚に戻ります。
    class Deck {
    public:
        //! 山札を作ります。
        //! @param  [in] seed 乱数の種。
        explicit Deck(std::uint32_t seed);

        //! 78 枚をすべて戻して切り混ぜます。
        void Shuffle();

        //! 上から 1 枚引きます。正逆は半々で決まります。
        //! @return 引いたカード。
        DrawnCard Draw();

        //! 山札の残りの枚数を返します。
        //! @return 残りの枚数。
        int Remaining() const { return static_cast<int>(m_order.size()) - m_next; }

    private:
        std::mt19937     m_random;
        std::vector<int> m_order;
        int              m_next = 0;
    };

    //! 乱数の種を時刻とデバイスから作ります。
    //! @return 乱数の種。
    std::uint32_t MakeSeed();

    //! 78 枚の表のマテリアル・画像と裏面、BGM が揃っているかをログに出します（--check-assets）。
    //! @return すべて揃っていれば true。
    bool CheckAssetFiles();

    //! シャッフルと 1 枚引きを繰り返し、カードと正逆の出方に偏りが無いかをログに出します（--test-deck）。
    //! @param  [in] trials 試行回数。
    //! @return 偏りが許容範囲なら true。
    bool TestDeckDistribution(int trials);

}    // namespace Tarot
