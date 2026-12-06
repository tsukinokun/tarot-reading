//----------------------------------------------------------------------------
//! @file   Localization.cpp
//! @brief  画面の文字とカードの文章の言語の実装
//----------------------------------------------------------------------------
#include <Game/Localization.hpp>

#include <Tarot/CardData.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/IO/HotReloadable.hpp>
#include <Tsukino/Core/Log.hpp>

#include <cereal/external/rapidjson/document.h>

#include <array>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Tarot {

    namespace {
        namespace Json = CEREAL_RAPIDJSON_NAMESPACE;

        using TextTable = std::unordered_map<std::string, std::string>;
        using CardTable = std::vector<CardText>;    // AllCards() の順

        Language g_language = Language::Japanese;

        bool Parse(const std::string& path, Json::Document& document) {
            const Tsukino::Core::Path file(path);
            if(!Tsukino::IO::FileSystem::Exists(file)) {
                Tsukino::Core::Log::Warn("Text table not found: " + path);
                return false;
            }
            const std::string text = Tsukino::IO::FileSystem::ReadText(file);
            document.Parse(text.c_str(), text.size());
            if(document.HasParseError() || !document.IsObject()) {
                Tsukino::Core::Log::Warn("Failed to parse text table: " + path);
                return false;
            }
            return true;
        }

        bool LoadText(const std::string& path, TextTable& table) {
            Json::Document document;
            if(!Parse(path, document)) {
                return false;
            }
            for(auto it = document.MemberBegin(); it != document.MemberEnd(); ++it) {
                if(it->value.IsString()) {
                    table[it->name.GetString()] = it->value.GetString();
                }
            }
            return true;
        }

        bool LoadCards(const std::string& path, CardTable& table) {
            Json::Document document;
            if(!Parse(path, document) || !document.HasMember("cards") || !document["cards"].IsObject()) {
                return false;
            }
            const auto& cards = document["cards"];
            table.assign(kCardCount, CardText{});
            auto get = [](const Json::Value& v, const char* key) {
                return v.HasMember(key) && v[key].IsString() ? std::string(v[key].GetString()) : std::string();
            };
            for(int i = 0; i < kCardCount; ++i) {
                const char* id = AllCards()[i].id;
                if(!cards.HasMember(id)) {
                    continue;
                }
                const auto& c = cards[id];
                table[i]      = {get(c, "name"), get(c, "uprightKeywords"), get(c, "uprightMessage"), get(c, "reversedKeywords"), get(c, "reversedMessage")};
            }
            return true;
        }

        std::string TextPath(Language language) {
            return std::string("Assets/Data/Text/") + LanguageCode(language) + ".json";
        }

        std::string CardPath(Language language) {
            return std::string("Assets/Data/Text/Cards.") + LanguageCode(language) + ".json";
        }

        const TextTable& Texts(Language language) {
            static Tsukino::IO::HotReloadable<TextTable> ja(Tsukino::Core::Path(TextPath(Language::Japanese)),
                                                            [](TextTable& t) { return LoadText(TextPath(Language::Japanese), t); });
            static Tsukino::IO::HotReloadable<TextTable> en(Tsukino::Core::Path(TextPath(Language::English)),
                                                            [](TextTable& t) { return LoadText(TextPath(Language::English), t); });
            return language == Language::English ? en.Get() : ja.Get();
        }

        const CardTable& Cards(Language language) {
            static Tsukino::IO::HotReloadable<CardTable> ja(Tsukino::Core::Path(CardPath(Language::Japanese)),
                                                            [](CardTable& t) { return LoadCards(CardPath(Language::Japanese), t); });
            static Tsukino::IO::HotReloadable<CardTable> en(Tsukino::Core::Path(CardPath(Language::English)),
                                                            [](CardTable& t) { return LoadCards(CardPath(Language::English), t); });
            return language == Language::English ? en.Get() : ja.Get();
        }
    }    // namespace

    void SetLanguage(Language language) {
        g_language = language;
    }

    Language CurrentLanguage() {
        return g_language;
    }

    const char* LanguageCode(Language language) {
        return language == Language::English ? "en" : "ja";
    }

    Language LanguageFromCode(const std::string& code) {
        return code == "en" ? Language::English : Language::Japanese;
    }

    std::string Text(std::string_view key) {
        const std::string k(key);
        const auto&       table = Texts(g_language);
        if(auto it = table.find(k); it != table.end()) {
            return it->second;
        }
        const auto& fallback = Texts(Language::Japanese);
        if(auto it = fallback.find(k); it != fallback.end()) {
            return it->second;
        }
        static std::unordered_set<std::string> warned;
        if(warned.insert(k).second) {
            Tsukino::Core::Log::Warn("Text: missing key '" + k + "'");
        }
        return k;
    }

    std::string Text(std::string_view key, std::initializer_list<std::pair<const char*, std::string>> args) {
        std::string text = Text(key);
        for(const auto& [name, value] : args) {
            const std::string token = std::string("{") + name + "}";
            for(size_t at = text.find(token); at != std::string::npos; at = text.find(token, at + value.size())) {
                text.replace(at, token.size(), value);
            }
        }
        return text;
    }

    const CardText& CardTextOf(int index) {
        const auto& table = Cards(g_language);
        if(index >= 0 && index < static_cast<int>(table.size()) && !table[index].name.empty()) {
            return table[index];
        }
        static const CardText empty{};
        const auto&           fallback = Cards(Language::Japanese);
        return index >= 0 && index < static_cast<int>(fallback.size()) ? fallback[index] : empty;
    }

    std::string MonthDayText(const std::string& isoDate) {
        if(isoDate.size() < 10) {
            return isoDate;
        }
        static const std::array<const char*, 12> months = {"January", "February", "March",     "April",   "May",      "June",
                                                           "July",    "August",   "September", "October", "November", "December"};
        const int month = std::stoi(isoDate.substr(5, 2));
        const int day   = std::stoi(isoDate.substr(8, 2));
        return Text("date.monthDay", {{"month", std::to_string(month)}, {"day", std::to_string(day)}, {"monthName", months[(month + 11) % 12]}});
    }

    bool TestText() {
        bool        ok = true;
        const auto& ja = Texts(Language::Japanese);
        const auto& en = Texts(Language::English);
        for(const auto& [k, v] : ja) {
            if(!en.count(k)) {
                Tsukino::Core::Log::Error("test-text: en is missing '" + k + "'");
                ok = false;
            }
        }
        for(const auto& [k, v] : en) {
            if(!ja.count(k)) {
                Tsukino::Core::Log::Error("test-text: ja is missing '" + k + "'");
                ok = false;
            }
        }
        for(Language language : {Language::Japanese, Language::English}) {
            const auto& cards = Cards(language);
            for(int i = 0; i < kCardCount; ++i) {
                const bool filled = i < static_cast<int>(cards.size()) && !cards[i].name.empty() && !cards[i].uprightKeywords.empty() &&
                                    !cards[i].uprightMessage.empty() && !cards[i].reversedKeywords.empty() && !cards[i].reversedMessage.empty();
                if(!filled) {
                    Tsukino::Core::Log::Error(std::string("test-text: ") + LanguageCode(language) + " card text missing for " + AllCards()[i].id);
                    ok = false;
                }
            }
        }
        Tsukino::Core::Log::Info("test-text: ja=" + std::to_string(ja.size()) + " en=" + std::to_string(en.size()) + (ok ? " OK" : " NG"));
        return ok;
    }

}    // namespace Tarot
