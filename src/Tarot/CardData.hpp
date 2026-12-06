//----------------------------------------------------------------------------
//! @file   CardData.hpp
//! @brief  タロット 78 枚の一覧（ID・組・番号）
//----------------------------------------------------------------------------
#pragma once
#include <array>
#include <string>

namespace Tarot {

    //! カードの組（大アルカナと小アルカナの 4 スート）です。
    enum class Arcana {
        Major,
        Wands,
        Cups,
        Swords,
        Pentacles,
    };

    //! 1 枚のカードです。名前と意味の文章は言語ごとの JSON にあり、CardTextOf(index) で引きます。
    struct CardInfo {
        const char* id;        // 素材と文章のキー（major00, cups14 など）
        const char* nameEn;    // 英語名（言語によらず、結果の紙に添える）
        Arcana      arcana;    // 組
        int         number;    // 大アルカナは 0〜21、小アルカナは 1〜14（11〜14 は宮廷札）
    };

    constexpr int kCardCount = 78;

    //! 78 枚すべて（大アルカナ 0〜21、ワンド・カップ・ソード・ペンタクルの順に 1〜14）を返します。
    //! @return カードの一覧。
    const std::array<CardInfo, kCardCount>& AllCards();

    //! カードの表のマテリアルのパスを返します。
    //! @param  [in] card カード。
    //! @return "Assets/Materials/Cards/<id>.tmat"。
    std::string FaceMaterialPath(const CardInfo& card);

    //! カードの裏のマテリアルのパスです（全カード共通）。
    inline constexpr const char* kBackMaterialPath = "Assets/Materials/Cards/back.tmat";

}    // namespace Tarot
