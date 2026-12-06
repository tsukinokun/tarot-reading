//----------------------------------------------------------------------------
//! @file   CardData.hpp
//! @brief  タロット 78 枚の名前と正位置・逆位置の意味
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

    //! 1 枚のカードの名前と意味です。
    struct CardInfo {
        const char* id;                  // 素材のファイル名（major00, cups14 など）
        const char* nameJa;              // 日本語名
        const char* nameEn;              // 英語名
        Arcana      arcana;              // 組
        int         number;              // 大アルカナは 0〜21、小アルカナは 1〜14（11〜14 は宮廷札）
        const char* uprightKeywords;     // 正位置のキーワード
        const char* uprightMessage;      // 正位置の短い解説
        const char* reversedKeywords;    // 逆位置のキーワード
        const char* reversedMessage;     // 逆位置の短い解説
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
