//----------------------------------------------------------------------------
//! @file   Spread.cpp
//! @brief  スプレッド 7 種類の定義の実装
//! @note   札は幅 0.62 m・高さ 1.07 m。+z が奥（画面の上）。名前とポジション名は Assets/Data/Text の spread.<key>.*
//----------------------------------------------------------------------------
#include <Tarot/Spread.hpp>

#include <Game/Localization.hpp>

#include <array>
#include <cmath>

namespace Tarot {

    namespace {
        constexpr float kQuarter = 1.5707963f;

        std::vector<SpreadPosition> Horoscope() {
            // 1 ハウスを左（9 時）に置き、反時計回り（下へ）に 12 まで並べる。中央に総合
            std::vector<SpreadPosition> positions;
            for(int i = 0; i < 12; ++i) {
                const float angle  = 3.1415926f + i * (3.1415926f / 6.0f);    // 180° から 30° ずつ（x=cos, z=sin で下へ回る）
                const float wobble = 0.05f * std::sin(i * 2.7f);
                positions.push_back({2.75f * std::cos(angle), 2.45f * std::sin(angle), wobble, false});
            }
            positions.push_back({0.0f, 0.0f, 0.03f, false});
            return positions;
        }

        std::array<SpreadInfo, static_cast<size_t>(SpreadId::Count)> MakeSpreads() {
            return {{
                {SpreadId::OneOracle, "one",
                 {{0.0f, 0.0f, 0.03f, false}}},
                {SpreadId::ThreeCard, "three",
                 {{-0.86f, -0.04f, -0.05f, false},
                  {0.02f, 0.04f, 0.02f, false},
                  {0.88f, -0.07f, 0.07f, false}}},
                {SpreadId::TwoChoice, "twochoice",
                 {{0.0f, -1.3f, 0.02f, false},
                  {-0.9f, 0.0f, -0.04f, false},
                  {0.92f, 0.03f, 0.05f, false},
                  {-1.78f, 1.28f, -0.07f, false},
                  {1.8f, 1.25f, 0.06f, false}}},
                {SpreadId::Hexagram, "hexagram",
                 {{0.02f, 1.55f, 0.03f, false},
                  {1.34f, -0.76f, 0.06f, false},
                  {-1.32f, -0.78f, -0.05f, false},
                  {0.0f, -1.55f, -0.02f, false},
                  {1.36f, 0.78f, -0.04f, false},
                  {-1.33f, 0.76f, 0.05f, false},
                  {0.0f, 0.0f, 0.02f, false}}},
                {SpreadId::Horseshoe, "horseshoe",
                 // 隣の札の上に名札を吊るしても届かないよう、横は札 1 枚半ずつ空ける
                 {{-3.0f, 1.9f, -0.08f, false},
                  {-2.0f, 0.6f, -0.05f, false},
                  {-1.0f, -0.4f, -0.02f, false},
                  {0.0f, -0.75f, 0.01f, false},
                  {1.01f, -0.38f, 0.03f, false},
                  {2.02f, 0.62f, 0.06f, false},
                  {3.01f, 1.88f, 0.09f, false}}},
                {SpreadId::CelticCross, "celtic",
                 {{-1.05f, 0.0f, 0.02f, false},
                  {-1.05f, 0.0f, kQuarter + 0.04f, true},
                  {-1.07f, 1.48f, -0.03f, false},
                  {-1.03f, -1.48f, 0.04f, false},
                  {-2.45f, 0.02f, -0.05f, false},
                  {0.6f, -0.02f, 0.05f, false},
                  {2.05f, -2.04f, 0.03f, false},
                  {2.07f, -0.68f, -0.02f, false},
                  {2.04f, 0.68f, 0.04f, false},
                  {2.06f, 2.04f, -0.03f, false}}},
                {SpreadId::Horoscope, "horoscope", Horoscope()},
            }};
        }
    }    // namespace

    const SpreadInfo& GetSpread(SpreadId id) {
        static const auto spreads = MakeSpreads();
        return spreads[static_cast<size_t>(id)];
    }

    std::string SpreadName(SpreadId id) {
        return Text(std::string("spread.") + GetSpread(id).key + ".name");
    }

    std::string SpreadTagline(SpreadId id) {
        return Text(std::string("spread.") + GetSpread(id).key + ".tagline");
    }

    std::string PositionName(SpreadId id, size_t index) {
        return Text(std::string("spread.") + GetSpread(id).key + "." + std::to_string(index) + ".name");
    }

    std::string PositionHint(SpreadId id, size_t index) {
        return Text(std::string("spread.") + GetSpread(id).key + "." + std::to_string(index) + ".hint");
    }

    bool FindSpread(const std::string& key, SpreadId& id) {
        for(int i = 0; i < static_cast<int>(SpreadId::Count); ++i) {
            if(key == GetSpread(static_cast<SpreadId>(i)).key) {
                id = static_cast<SpreadId>(i);
                return true;
            }
        }
        return false;
    }

}    // namespace Tarot
