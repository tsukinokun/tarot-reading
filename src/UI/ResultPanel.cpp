//----------------------------------------------------------------------------
//! @file   ResultPanel.cpp
//! @brief  画面右の結果の紙の実装
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>
#include <Game/Localization.hpp>
#include <UI/ResultPanel.hpp>

#include <Tarot/CardData.hpp>
#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>

#include <algorithm>

namespace Tarot::UI {

    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        const hlslpp::float2 kPanelTopLeft(806.0f, 86.0f);
        constexpr float      kLeft      = 64.0f;     // 紙の中の文字の左端
        constexpr float      kTextWidth = 330.0f;    // 折り返す幅
    }    // namespace

    void ResultPanel::Create(Tsukino::ECS::Scene& scene, const std::string& kicker, const std::string& footer) {
        m_root = Image(scene, Images::kPanelResult, kPanelTopLeft, 20, entt::null, true);
        AddFloat(scene, m_root, 101, false, 2.0f);

        // 一番上の小さな見出しは、上の金の線（紙の 43〜52px）より下、左上の菱形の飾りより右に置く
        m_kicker      = Label(scene, kicker, hlslpp::float2(kLeft + 34, 60), TextStyle::Whisper, m_root, 30);
        m_heading     = Label(scene, "", hlslpp::float2(kLeft - 2, 84), TextStyle::Heading, m_root, 30, kTextWidth);
        m_hint        = Label(scene, "", hlslpp::float2(kLeft, 128), TextStyle::Whisper, m_root, 30, kTextWidth);
        m_cardName    = Label(scene, "", hlslpp::float2(kLeft - 3, 170), TextStyle::Heading, m_root, 30, kTextWidth, 0.86f);
        scene.GetRegistry().GetComponent<FontComponent>(m_cardName).maxWidth = kTextWidth;    // 長い札の名前は一行のまま縮める
        m_orientation = Label(scene, "", hlslpp::float2(kLeft + 2, 222), TextStyle::Whisper, m_root, 30, kTextWidth);
        m_keywords    = Label(scene, "", hlslpp::float2(kLeft, 258), TextStyle::Heading, m_root, 30, kTextWidth, 0.5f);
        scene.GetRegistry().GetComponent<FontComponent>(m_keywords).maxWidth = kTextWidth;    // 一行のまま縮める
        m_message     = Label(scene, "", hlslpp::float2(kLeft, 302), TextStyle::Body, m_root, 30, kTextWidth);
        m_intro       = Label(scene, "", hlslpp::float2(kLeft, 140), TextStyle::Body, m_root, 30, kTextWidth);
        // 操作の案内（3 行）。左下の角の渦の飾りにかからないよう、本文より右から書く
        Label(scene, footer, hlslpp::float2(kLeft + 24, 418), TextStyle::Whisper, m_root, 30, kTextWidth - 18.0f, 0.36f);
    }

    void ResultPanel::SetText(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity e, const std::string& text) {
        auto& registry = scene.GetRegistry();
        registry.GetComponent<FontComponent>(e).text = text;
        if(registry.HasComponent<TypewriterComponent>(e)) {
            registry.RemoveComponent<TypewriterComponent>(e);
        }
    }

    void ResultPanel::SetKicker(Tsukino::ECS::Scene& scene, const std::string& kicker) {
        SetText(scene, m_kicker, kicker);
    }

    void ResultPanel::ShowIntro(Tsukino::ECS::Scene& scene, const std::string& heading, const std::string& body) {
        const std::string wrapped = WrapText(heading, kTextWidth, TextStyle::Heading);
        SetText(scene, m_heading, wrapped);
        // 見出しが折り返したら、そのぶん案内を下げる
        const auto lines = static_cast<float>(std::count(wrapped.begin(), wrapped.end(), '\n'));
        auto&      t     = scene.GetRegistry().GetComponent<TransformComponent>(m_intro);
        t.position       = hlslpp::float3(kLeft, 140.0f + lines * 38.0f, 0.0f);
        t.dirty          = true;
        SetText(scene, m_hint, "");
        SetText(scene, m_cardName, "");
        SetText(scene, m_orientation, "");
        SetText(scene, m_keywords, "");
        SetText(scene, m_message, "");
        Typewrite(scene, m_intro, WrapText(body, kTextWidth, TextStyle::Body), 0.3f, 30.0f);
    }

    void ResultPanel::ShowCard(Tsukino::ECS::Scene& scene, const std::string& position, const std::string& hint, int cardIndex, bool reversed) {
        const auto&       info     = AllCards()[cardIndex];
        const auto&       text     = CardTextOf(cardIndex);
        const std::string heading  = WrapText(position, kTextWidth, TextStyle::Heading);
        const std::string hintText = WrapText(hint, kTextWidth, TextStyle::Whisper);
        const std::string keywords = reversed ? text.reversedKeywords : text.uprightKeywords;    // 一行のまま（長ければ縮む）
        SetText(scene, m_intro, "");
        SetText(scene, m_heading, heading);
        SetText(scene, m_hint, hintText);
        SetText(scene, m_cardName, text.name);
        // 大アルカナは名前を褪せた金にして、きらめきを 1 回流す
        const bool major = info.arcana == Arcana::Major;
        scene.GetRegistry().GetComponent<FontComponent>(m_cardName).color = major ? Srgb(0.62f, 0.4f, 0.12f) : Srgb(0.2f, 0.12f, 0.09f);
        if(major) {
            Fx::AddGlint(scene, m_root, cardIndex, true);
        }
        // 英語のときは英語名を重ねて書かない
        SetText(scene, m_orientation, Text(reversed ? "card.reversed" : "card.upright") + (CurrentLanguage() == Language::English ? std::string() : "　―　" + std::string(info.nameEn)));
        SetText(scene, m_keywords, keywords);
        Typewrite(scene, m_message, WrapText(reversed ? text.reversedMessage : text.uprightMessage, kTextWidth, TextStyle::Body), 0.25f, 30.0f);

        // 折り返した行数に合わせて上から積み直す（長いキーワードや見出しが下の文字にかぶらないように）
        auto lines = [](const std::string& text) { return text.empty() ? 0.0f : 1.0f + static_cast<float>(std::count(text.begin(), text.end(), '\n')); };
        float y   = 84.0f;
        auto  put = [&](Tsukino::ECS::Entity e, float x, float height) {
            auto& t    = scene.GetRegistry().GetComponent<TransformComponent>(e);
            t.position = hlslpp::float3(x, y, 0.0f);
            t.dirty    = true;
            y += height;
        };
        put(m_heading, kLeft - 2, lines(heading) * 36.0f + 6.0f);
        put(m_hint, kLeft, lines(hintText) * 22.0f + 18.0f);
        put(m_cardName, kLeft - 3, 52.0f);
        put(m_orientation, kLeft + 2, 36.0f);
        put(m_keywords, kLeft, lines(keywords) * 30.0f + 14.0f);
        put(m_message, kLeft, 0.0f);
        UITweenUtility::Punch(scene.GetRegistry(), m_root, 0.025f, 0.4f);
    }

    bool ResultPanel::IsHovered(Tsukino::ECS::Scene& scene) const {
        const auto* pointer = scene.GetRegistry().try_get<PointerTargetComponent>(m_root);
        return pointer && pointer->hovered;
    }

}    // namespace Tarot::UI
