//----------------------------------------------------------------------------
//! @file   CardData.cpp
//! @brief  タロット 78 枚の一覧の実装
//! @note   名前と意味の文章は Assets/Data/Text/Cards.<言語>.json（CardTextOf で引く）
//----------------------------------------------------------------------------
#include <Tarot/CardData.hpp>

namespace Tarot {

    namespace {
        // clang-format off
        constexpr std::array<CardInfo, kCardCount> kCards = {{
            // ===== 大アルカナ =====
            {"major00", "The Fool", Arcana::Major, 0},
            {"major01", "The Magician", Arcana::Major, 1},
            {"major02", "The High Priestess", Arcana::Major, 2},
            {"major03", "The Empress", Arcana::Major, 3},
            {"major04", "The Emperor", Arcana::Major, 4},
            {"major05", "The Hierophant", Arcana::Major, 5},
            {"major06", "The Lovers", Arcana::Major, 6},
            {"major07", "The Chariot", Arcana::Major, 7},
            {"major08", "Strength", Arcana::Major, 8},
            {"major09", "The Hermit", Arcana::Major, 9},
            {"major10", "Wheel of Fortune", Arcana::Major, 10},
            {"major11", "Justice", Arcana::Major, 11},
            {"major12", "The Hanged Man", Arcana::Major, 12},
            {"major13", "Death", Arcana::Major, 13},
            {"major14", "Temperance", Arcana::Major, 14},
            {"major15", "The Devil", Arcana::Major, 15},
            {"major16", "The Tower", Arcana::Major, 16},
            {"major17", "The Star", Arcana::Major, 17},
            {"major18", "The Moon", Arcana::Major, 18},
            {"major19", "The Sun", Arcana::Major, 19},
            {"major20", "Judgement", Arcana::Major, 20},
            {"major21", "The World", Arcana::Major, 21},

            // ===== ワンド（火・情熱と行動） =====
            {"wands01", "Ace of Wands", Arcana::Wands, 1},
            {"wands02", "Two of Wands", Arcana::Wands, 2},
            {"wands03", "Three of Wands", Arcana::Wands, 3},
            {"wands04", "Four of Wands", Arcana::Wands, 4},
            {"wands05", "Five of Wands", Arcana::Wands, 5},
            {"wands06", "Six of Wands", Arcana::Wands, 6},
            {"wands07", "Seven of Wands", Arcana::Wands, 7},
            {"wands08", "Eight of Wands", Arcana::Wands, 8},
            {"wands09", "Nine of Wands", Arcana::Wands, 9},
            {"wands10", "Ten of Wands", Arcana::Wands, 10},
            {"wands11", "Page of Wands", Arcana::Wands, 11},
            {"wands12", "Knight of Wands", Arcana::Wands, 12},
            {"wands13", "Queen of Wands", Arcana::Wands, 13},
            {"wands14", "King of Wands", Arcana::Wands, 14},

            // ===== カップ（水・感情と愛） =====
            {"cups01", "Ace of Cups", Arcana::Cups, 1},
            {"cups02", "Two of Cups", Arcana::Cups, 2},
            {"cups03", "Three of Cups", Arcana::Cups, 3},
            {"cups04", "Four of Cups", Arcana::Cups, 4},
            {"cups05", "Five of Cups", Arcana::Cups, 5},
            {"cups06", "Six of Cups", Arcana::Cups, 6},
            {"cups07", "Seven of Cups", Arcana::Cups, 7},
            {"cups08", "Eight of Cups", Arcana::Cups, 8},
            {"cups09", "Nine of Cups", Arcana::Cups, 9},
            {"cups10", "Ten of Cups", Arcana::Cups, 10},
            {"cups11", "Page of Cups", Arcana::Cups, 11},
            {"cups12", "Knight of Cups", Arcana::Cups, 12},
            {"cups13", "Queen of Cups", Arcana::Cups, 13},
            {"cups14", "King of Cups", Arcana::Cups, 14},

            // ===== ソード（風・思考と言葉） =====
            {"swords01", "Ace of Swords", Arcana::Swords, 1},
            {"swords02", "Two of Swords", Arcana::Swords, 2},
            {"swords03", "Three of Swords", Arcana::Swords, 3},
            {"swords04", "Four of Swords", Arcana::Swords, 4},
            {"swords05", "Five of Swords", Arcana::Swords, 5},
            {"swords06", "Six of Swords", Arcana::Swords, 6},
            {"swords07", "Seven of Swords", Arcana::Swords, 7},
            {"swords08", "Eight of Swords", Arcana::Swords, 8},
            {"swords09", "Nine of Swords", Arcana::Swords, 9},
            {"swords10", "Ten of Swords", Arcana::Swords, 10},
            {"swords11", "Page of Swords", Arcana::Swords, 11},
            {"swords12", "Knight of Swords", Arcana::Swords, 12},
            {"swords13", "Queen of Swords", Arcana::Swords, 13},
            {"swords14", "King of Swords", Arcana::Swords, 14},

            // ===== ペンタクル（地・お金と暮らし） =====
            {"pentacles01", "Ace of Pentacles", Arcana::Pentacles, 1},
            {"pentacles02", "Two of Pentacles", Arcana::Pentacles, 2},
            {"pentacles03", "Three of Pentacles", Arcana::Pentacles, 3},
            {"pentacles04", "Four of Pentacles", Arcana::Pentacles, 4},
            {"pentacles05", "Five of Pentacles", Arcana::Pentacles, 5},
            {"pentacles06", "Six of Pentacles", Arcana::Pentacles, 6},
            {"pentacles07", "Seven of Pentacles", Arcana::Pentacles, 7},
            {"pentacles08", "Eight of Pentacles", Arcana::Pentacles, 8},
            {"pentacles09", "Nine of Pentacles", Arcana::Pentacles, 9},
            {"pentacles10", "Ten of Pentacles", Arcana::Pentacles, 10},
            {"pentacles11", "Page of Pentacles", Arcana::Pentacles, 11},
            {"pentacles12", "Knight of Pentacles", Arcana::Pentacles, 12},
            {"pentacles13", "Queen of Pentacles", Arcana::Pentacles, 13},
            {"pentacles14", "King of Pentacles", Arcana::Pentacles, 14},
        }};
        // clang-format on
    }    // namespace

    const std::array<CardInfo, kCardCount>& AllCards() {
        return kCards;
    }

    std::string FaceMaterialPath(const CardInfo& card) {
        return std::string("Assets/Materials/Cards/") + card.id + ".tmat";
    }

}    // namespace Tarot
