//----------------------------------------------------------------------------
//! @file   History.cpp
//! @brief  占いの記録の実装
//! @note   1 行の書式: 日時 \t スプレッドのキー \t 今日の一枚なら daily \t major17,cups03r,...（r は逆位置）
//----------------------------------------------------------------------------
#include <Tarot/History.hpp>

#include <Tsukino/Core/Log.hpp>

#include <chrono>
#include <ctime>
#include <sstream>

namespace Tarot {

    namespace {
        std::vector<std::string> Split(const std::string& text, char separator) {
            std::vector<std::string> parts;
            std::string              part;
            std::istringstream       is(text);
            while(std::getline(is, part, separator)) {
                parts.push_back(part);
            }
            return parts;
        }

        int FindCard(const std::string& id) {
            const auto& cards = AllCards();
            for(int i = 0; i < kCardCount; ++i) {
                if(id == cards[i].id) {
                    return i;
                }
            }
            return -1;
        }

        std::string Format(const HistoryEntry& entry) {
            std::string line = entry.time + "\t" + GetSpread(entry.spread).key + "\t" + (entry.daily ? "daily" : "-") + "\t";
            for(size_t i = 0; i < entry.cards.size(); ++i) {
                line += (i ? "," : "") + std::string(AllCards()[entry.cards[i].index].id) + (entry.cards[i].reversed ? "r" : "");
            }
            return line;
        }

        std::string TimeText(const char* format) {
            const std::time_t now = std::time(nullptr);
            std::tm           local{};
            localtime_s(&local, &now);
            char buffer[32] = {};
            std::strftime(buffer, sizeof(buffer), format, &local);
            return buffer;
        }
    }    // namespace

    Tsukino::Core::Path HistoryPath() {
        return Tsukino::IO::FileSystem::GetUserDataPath("Tsukino", "Tarot") / "history.txt";
    }

    std::vector<HistoryEntry> LoadHistory(const Tsukino::Core::Path& path) {
        std::vector<HistoryEntry> entries;
        if(!Tsukino::IO::FileSystem::Exists(path)) {
            return entries;
        }
        for(const auto& line : Split(Tsukino::IO::FileSystem::ReadText(path), '\n')) {
            const auto cols = Split(line, '\t');
            if(cols.size() < 4) {
                continue;
            }
            HistoryEntry entry;
            entry.time  = cols[0];
            entry.daily = cols[2] == "daily";
            if(!FindSpread(cols[1], entry.spread)) {
                continue;
            }
            bool ok = true;
            for(auto id : Split(cols[3], ',')) {
                if(!id.empty() && id.back() == '\r') {
                    id.pop_back();
                }
                DrawnCard card;
                card.reversed = !id.empty() && id.back() == 'r';
                if(card.reversed) {
                    id.pop_back();
                }
                card.index = FindCard(id);
                ok         = ok && card.index >= 0;
                entry.cards.push_back(card);
            }
            if(ok && entry.cards.size() == GetSpread(entry.spread).positions.size()) {
                entries.push_back(std::move(entry));
            }
        }
        return entries;
    }

    bool AppendHistory(const HistoryEntry& entry, const Tsukino::Core::Path& path) {
        auto entries = LoadHistory(path);
        entries.push_back(entry);
        const size_t skip = entries.size() > kHistoryLimit ? entries.size() - kHistoryLimit : 0;
        std::string  text;
        for(size_t i = skip; i < entries.size(); ++i) {
            text += Format(entries[i]) + "\n";
        }
        if(!Tsukino::IO::FileSystem::WriteText(path, text)) {
            Tsukino::Core::Log::Error("history: failed to write " + path.string());
            return false;
        }
        return true;
    }

    std::string NowText() {
        return TimeText("%Y-%m-%d %H:%M");
    }

    std::string TodayText() {
        return TimeText("%Y-%m-%d");
    }

    bool TestHistory() {
        const Tsukino::Core::Path path = Tsukino::IO::FileSystem::GetUserDataPath("Tsukino", "Tarot") / "history_test.txt";
        Tsukino::IO::FileSystem::WriteText(path, "");
        Deck deck(42u);
        for(size_t n = 0; n < kHistoryLimit + 5; ++n) {
            HistoryEntry entry;
            entry.time   = "2026-12-06 00:" + std::to_string(n % 60);
            entry.spread = static_cast<SpreadId>(n % static_cast<size_t>(SpreadId::Count));
            entry.daily  = n == 3;
            deck.Shuffle();
            for(size_t i = 0; i < GetSpread(entry.spread).positions.size(); ++i) {
                entry.cards.push_back(deck.Draw());
            }
            AppendHistory(entry, path);
        }
        const auto entries = LoadHistory(path);
        // 上限で古い 5 件が消え、先頭が 6 件目（n=5）、末尾が最後に足した物（n=204）になっていること
        const bool ok = entries.size() == kHistoryLimit && entries.back().spread == static_cast<SpreadId>((kHistoryLimit + 4) % 7) &&
                        entries.front().spread == static_cast<SpreadId>(5 % 7) && !entries.front().daily;
        Tsukino::Core::Log::Info("test-history: entries=" + std::to_string(entries.size()) + (ok ? " OK" : " NG") + " (" + path.string() + ")");
        Tsukino::IO::FileSystem::WriteText(path, "");
        return ok;
    }

}    // namespace Tarot
