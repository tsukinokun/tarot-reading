//----------------------------------------------------------------------------
//! @file   Deck.cpp
//! @brief  78 枚の山札の実装
//----------------------------------------------------------------------------
#include <Tarot/Deck.hpp>

#include <Tsukino/Core/Log.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <numeric>
#include <string>

namespace Tarot {

    Deck::Deck(std::uint32_t seed)
        : m_random(seed)
        , m_order(kCardCount) {
        Shuffle();
    }

    void Deck::Shuffle() {
        std::iota(m_order.begin(), m_order.end(), 0);
        std::shuffle(m_order.begin(), m_order.end(), m_random);
        m_next = 0;
    }

    DrawnCard Deck::Draw() {
        if(m_next >= static_cast<int>(m_order.size())) {
            Shuffle();
        }
        DrawnCard card;
        card.index    = m_order[m_next++];
        card.reversed = std::bernoulli_distribution(0.5)(m_random);
        return card;
    }

    std::uint32_t MakeSeed() {
        std::random_device device;
        const auto         ticks = static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
        return device() ^ static_cast<std::uint32_t>(ticks) ^ static_cast<std::uint32_t>(ticks >> 32);
    }

    bool CheckAssetFiles() {
        namespace fs = std::filesystem;
        int  missing = 0;
        auto check   = [&missing](const std::string& path) {
            if(!fs::exists(path)) {
                Tsukino::Core::Log::Error("check-assets: missing " + path);
                ++missing;
            }
        };
        for(const auto& card : AllCards()) {
            check(FaceMaterialPath(card));
            check(std::string("Assets/Textures/Cards/") + card.id + ".jpg");
        }
        check(kBackMaterialPath);
        check("Assets/Textures/Cards/back.jpg");
        check("Assets/Music/gymnopedie1.mp3");
        check("Assets/Music/gymnopedie2.mp3");
        check("Assets/Music/debussy_terrasse.mp3");
        check("Assets/Music/nocturne_op72_1.mp3");
        check("Assets/Music/nocturne_op55_2.mp3");
        check("Assets/Fonts/Mincho.dfont");
        check("Assets/Icon/App.ico");
        check("Assets/Data/Tuning.json");
        for(const char* text : {"ja", "en"}) {
            check(std::string("Assets/Data/Text/") + text + ".json");
            check(std::string("Assets/Data/Text/Cards.") + text + ".json");
        }
        check("Assets/Fonts/MinchoBold.dfont");
        check("Assets/Fonts/ShipporiMincho-Regular.ttf");
        check("Assets/Fonts/ShipporiMincho-Bold.ttf");
        Tsukino::Core::Log::Info("check-assets: " + std::to_string(AllCards().size()) + " cards, missing " + std::to_string(missing));
        return missing == 0;
    }

    bool TestDeckDistribution(int trials) {
        // 毎回シャッフルして一番上の 1 枚を数える。各カードの期待値は trials / 78
        Deck                               deck(12345u);
        std::array<int, kCardCount>        counts{};
        int                                reversed = 0;
        for(int i = 0; i < trials; ++i) {
            deck.Shuffle();
            const DrawnCard card = deck.Draw();
            ++counts[card.index];
            reversed += card.reversed ? 1 : 0;
        }

        // カイ二乗（自由度 77。0.1% 水準の境目はおよそ 122）
        const double expected = static_cast<double>(trials) / kCardCount;
        double       chi2     = 0.0;
        for(int c : counts) {
            chi2 += (c - expected) * (c - expected) / expected;
        }
        const auto [minIt, maxIt] = std::minmax_element(counts.begin(), counts.end());
        const double reversedRate = static_cast<double>(reversed) / trials;
        const bool   ok           = chi2 < 122.0 && std::abs(reversedRate - 0.5) < 0.01;

        Tsukino::Core::Log::Info("test-deck: trials=" + std::to_string(trials) + " expected=" + std::to_string(expected) +
                                 " min=" + std::to_string(*minIt) + " max=" + std::to_string(*maxIt) + " chi2=" + std::to_string(chi2) +
                                 " reversed=" + std::to_string(reversedRate) + (ok ? " OK" : " NG"));

        // 1 回の占いで同じカードが 2 度出ないこと（ケルト十字の 10 枚）
        Deck dealer(777u);
        for(int round = 0; round < 1000; ++round) {
            dealer.Shuffle();
            std::array<bool, kCardCount> seen{};
            for(int i = 0; i < 10; ++i) {
                const int index = dealer.Draw().index;
                if(seen[index]) {
                    Tsukino::Core::Log::Error("test-deck: duplicate card in one reading");
                    return false;
                }
                seen[index] = true;
            }
        }
        return ok;
    }

}    // namespace Tarot
