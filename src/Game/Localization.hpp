//----------------------------------------------------------------------------
//! @file   Localization.hpp
//! @brief  画面の文字とカードの文章の言語（日本語・英語）
//! @detail 文字は Assets/Data/Text/<言語>.json に「キー → 文字列」、カードの文章は Cards.<言語>.json に置き、
//!         Text("key") / CardTextOf(index) で引く。Debug ビルドでは保存し直すとその場で読み直す。
//----------------------------------------------------------------------------
#pragma once
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

namespace Tarot {

    enum class Language {
        Japanese,
        English,
    };

    //! 表示の言語を設定します。
    void SetLanguage(Language language);

    //! 表示の言語を返します。
    Language CurrentLanguage();

    //! 言語の記号（ja / en）を返します。
    const char* LanguageCode(Language language);

    //! 記号から言語を返します（知らない記号は日本語）。
    Language LanguageFromCode(const std::string& code);

    //! キーの文字列を返します。今の言語に無ければ日本語、それも無ければキーそのもの。
    std::string Text(std::string_view key);

    //! キーの文字列の {名前} を置き換えて返します（例: Text("history.count", {{"n", "3"}})）。
    std::string Text(std::string_view key, std::initializer_list<std::pair<const char*, std::string>> args);

    //! カードの文章です。
    struct CardText {
        std::string name;
        std::string uprightKeywords;
        std::string uprightMessage;
        std::string reversedKeywords;
        std::string reversedMessage;
    };

    //! 今の言語のカードの文章を返します（無ければ日本語）。
    //! @param  [in] index AllCards() の添字。
    const CardText& CardTextOf(int index);

    //! 2026-12-06 を今の言語の「月日」（12月6日 / December 6）にします。
    std::string MonthDayText(const std::string& isoDate);

    //! 日本語と英語の表のキーが揃い、78 枚の文章がすべてあるかを確かめます（--test-text）。
    bool TestText();

}    // namespace Tarot
