//----------------------------------------------------------------------------
//! @file   History.hpp
//! @brief  占いの記録（ユーザー用のフォルダの history.txt に 1 行 1 回分）
//----------------------------------------------------------------------------
#pragma once
#include <Tarot/Deck.hpp>
#include <Tarot/Spread.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>

#include <string>
#include <vector>

namespace Tarot {

    //! 1 回分の占いです。
    struct HistoryEntry {
        std::string            time;      // 日時（2026-12-06 13:05）
        SpreadId               spread = SpreadId::OneOracle;
        bool                   daily  = false;    // 今日の一枚か
        std::vector<DrawnCard> cards;     // ポジションの順
    };

    constexpr size_t kHistoryLimit = 200;    // 残す件数（古い物から消す）

    //! 記録のファイルのパスを返します。
    Tsukino::Core::Path HistoryPath();

    //! 記録を読みます（古い順）。
    //! @param  [in] path ファイル。
    std::vector<HistoryEntry> LoadHistory(const Tsukino::Core::Path& path = HistoryPath());

    //! 記録を 1 件足して保存します（上限を超えた古い物は消す）。
    //! @return 保存できれば true。
    bool AppendHistory(const HistoryEntry& entry, const Tsukino::Core::Path& path = HistoryPath());

    //! 今の日時を記録の書式で返します。
    std::string NowText();

    //! 今日の日付（2026-12-06）を返します。
    std::string TodayText();

    //! 書いて読み戻し、件数の上限も確かめます（--test-history）。
    bool TestHistory();

}    // namespace Tarot
