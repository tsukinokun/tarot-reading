//----------------------------------------------------------------------------
//! @file   Spread.cpp
//! @brief  スプレッド 7 種類の定義の実装
//! @note   札は幅 0.62 m・高さ 1.07 m。+z が奥（画面の上）
//----------------------------------------------------------------------------
#include <Tarot/Spread.hpp>

#include <array>
#include <cmath>

namespace Tarot {

    namespace {
        constexpr float kQuarter = 1.5707963f;

        std::vector<SpreadPosition> Horoscope() {
            // 1 ハウスを左（9 時）に置き、反時計回り（下へ）に 12 まで並べる。中央に総合
            static const std::array<std::array<const char*, 2>, 12> houses = {{
                {"第1ハウス", "自分自身・第一印象"},
                {"第2ハウス", "お金・持ち物・才能"},
                {"第3ハウス", "学び・身近な人・伝えること"},
                {"第4ハウス", "家庭・心の拠り所"},
                {"第5ハウス", "恋愛・楽しみ・創造"},
                {"第6ハウス", "仕事の日々・健康"},
                {"第7ハウス", "パートナー・対人関係"},
                {"第8ハウス", "深い絆・受け継ぐもの"},
                {"第9ハウス", "旅・理想・学問"},
                {"第10ハウス", "社会・仕事の評価"},
                {"第11ハウス", "友人・仲間・希望"},
                {"第12ハウス", "心の奥・隠れたもの"},
            }};
            std::vector<SpreadPosition> positions;
            for(int i = 0; i < 12; ++i) {
                const float angle = 3.1415926f + i * (3.1415926f / 6.0f);    // 180° から 30° ずつ（x=cos, z=sin で下へ回る）
                const float wobble = 0.05f * std::sin(i * 2.7f);
                positions.push_back({houses[i][0], houses[i][1], 2.75f * std::cos(angle), 2.45f * std::sin(angle), wobble, false});
            }
            positions.push_back({"総合", "全体を通したテーマ", 0.0f, 0.0f, 0.03f, false});
            return positions;
        }

        std::array<SpreadInfo, static_cast<size_t>(SpreadId::Count)> MakeSpreads() {
            return {{
                {SpreadId::OneOracle, "one", "ひとつの月", "一枚の札に、いま必要な言葉を聞く",
                 {{"答え", "いまのあなたへの言葉", 0.0f, 0.0f, 0.03f, false}}},
                {SpreadId::ThreeCard, "three", "三つの星", "過ぎた日、いま、これからを並べて読む",
                 {{"過去", "ここまでの流れ", -0.86f, -0.04f, -0.05f, false},
                  {"現在", "いまの状態", 0.02f, 0.04f, 0.02f, false},
                  {"未来", "このまま進んだ先", 0.88f, -0.07f, 0.07f, false}}},
                {SpreadId::TwoChoice, "twochoice", "二つの道", "迷っている二つの道の行く先を比べる",
                 {{"現状", "いまのあなたの状況", 0.0f, -1.3f, 0.02f, false},
                  {"Aの近未来", "Aを選んだときに起きること", -0.9f, 0.0f, -0.04f, false},
                  {"Bの近未来", "Bを選んだときに起きること", 0.92f, 0.03f, 0.05f, false},
                  {"Aの結果", "Aを選んだ先の結末", -1.78f, 1.28f, -0.07f, false},
                  {"Bの結果", "Bを選んだ先の結末", 1.8f, 1.25f, 0.06f, false}}},
                {SpreadId::Hexagram, "hexagram", "六芒の星", "二つの三角形で、恋や人との関わりを読む",
                 {{"過去", "二人のこれまで", 0.02f, 1.55f, 0.03f, false},
                  {"現在", "いまの関係", 1.34f, -0.76f, 0.06f, false},
                  {"未来", "この先の流れ", -1.32f, -0.78f, -0.05f, false},
                  {"対策", "とるべき行動", 0.0f, -1.55f, -0.02f, false},
                  {"周囲", "まわりの影響", 1.36f, 0.78f, -0.04f, false},
                  {"本音", "相手（または自分）の本心", -1.33f, 0.76f, 0.05f, false},
                  {"結果", "最終的な答え", 0.0f, 0.0f, 0.02f, false}}},
                {SpreadId::Horseshoe, "horseshoe", "蹄の弧", "七枚の弧で、悩みの成り行きを順に追う",
                 {{"過去", "悩みの始まり", -2.25f, 1.15f, -0.08f, false},
                  {"現在", "いまの状態", -1.5f, 0.3f, -0.05f, false},
                  {"近未来", "すぐ先に起きること", -0.76f, -0.32f, -0.02f, false},
                  {"対策", "とるべき行動", 0.0f, -0.55f, 0.01f, false},
                  {"周囲", "まわりの人や環境", 0.77f, -0.3f, 0.03f, false},
                  {"障害", "妨げになるもの", 1.52f, 0.32f, 0.06f, false},
                  {"結果", "最終的な行き先", 2.26f, 1.13f, 0.09f, false}}},
                {SpreadId::CelticCross, "celtic", "ケルトの十字", "十枚で、悩みの根から行く末までを深く読む",
                 {{"現在", "いまの状況の核心", -1.05f, 0.0f, 0.02f, false},
                  {"障害", "立ちはだかるもの", -1.05f, 0.0f, kQuarter + 0.04f, true},
                  {"目標", "意識していること・望み", -1.07f, 1.48f, -0.03f, false},
                  {"根底", "心の奥にあるもの", -1.03f, -1.48f, 0.04f, false},
                  {"過去", "過ぎ去りつつあること", -2.45f, 0.02f, -0.05f, false},
                  {"近未来", "これから起きること", 0.6f, -0.02f, 0.05f, false},
                  {"立場", "あなたの姿勢", 2.05f, -2.04f, 0.03f, false},
                  {"周囲", "まわりの状況", 2.07f, -0.68f, -0.02f, false},
                  {"願望と恐れ", "望むこと・恐れること", 2.04f, 0.68f, 0.04f, false},
                  {"最終結果", "行き着く先", 2.06f, 2.04f, -0.03f, false}}},
                {SpreadId::Horoscope, "horoscope", "十二の宮", "十二の宮に一枚ずつ、暮らしの全体を見渡す", Horoscope()},
            }};
        }
    }    // namespace

    const SpreadInfo& GetSpread(SpreadId id) {
        static const auto spreads = MakeSpreads();
        return spreads[static_cast<size_t>(id)];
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
