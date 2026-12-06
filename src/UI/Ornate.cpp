//----------------------------------------------------------------------------
//! @file   Ornate.cpp
//! @brief  紙・札の画像と明朝体の文字の置き方の実装
//----------------------------------------------------------------------------
#include <UI/Ornate.hpp>

#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <array>
#include <vector>
#include <cmath>

namespace Tarot::UI {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        constexpr const char* kFontRegular = "Assets/Fonts/Mincho.dfont";
        constexpr const char* kFontBold    = "Assets/Fonts/MinchoBold.dfont";

        struct StyleSpec {
            bool           bold;
            float          scale;
            hlslpp::float4 color;
            hlslpp::float4 outline;
            float          outlineWidth;
        };

        StyleSpec Spec(TextStyle style) {
            const auto ink  = Srgb(0.20f, 0.12f, 0.09f);
            const auto dark = Srgb(0.10f, 0.05f, 0.04f);
            switch(style) {
                case TextStyle::Title:
                    return {true, 1.0f, Srgb(0.93f, 0.80f, 0.53f), dark, 2.5f};
                case TextStyle::Heading:
                    return {true, 0.62f, ink, ink, 0.0f};
                case TextStyle::Body:
                    return {false, 0.55f, Srgb(0.22f, 0.13f, 0.10f), ink, 0.0f};
                case TextStyle::Whisper:
                    return {false, 0.42f, Srgb(0.43f, 0.31f, 0.22f), ink, 0.0f};
                case TextStyle::Seal:
                    return {true, 0.42f, Srgb(0.96f, 0.86f, 0.66f), Srgb(0.25f, 0.04f, 0.03f), 2.0f};
            }
            return {false, 0.5f, ink, ink, 0.0f};
        }
    }    // namespace

    std::string WrapText(const std::string& text, float maxWidth, TextStyle style, float scale) {
        if(maxWidth <= 0.0f) {
            return text;
        }
        const StyleSpec spec = Spec(style);
        const float     em   = (spec.bold ? 48.0f : 40.0f) * (scale > 0.0f ? scale : spec.scale);    // .dfont の Size × 倍率
        // 行頭に来てはいけない文字
        static const std::string kNoStart = "、。，．・：；？！ー）」』】〉》｝,.!?)";

        // 欧文は単語ごと、和文は 1 文字ごとに区切る
        std::vector<std::string> tokens;
        for(size_t i = 0; i < text.size();) {
            const unsigned char c   = static_cast<unsigned char>(text[i]);
            const size_t        len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : 4;
            if(c < 0x80 && c != ' ' && c != '\n' && !tokens.empty() && !tokens.back().empty() &&
               static_cast<unsigned char>(tokens.back().back()) < 0x80 && tokens.back().back() != ' ' && tokens.back().back() != '\n') {
                tokens.back() += text[i];    // 欧文の単語を続ける
            } else {
                tokens.push_back(text.substr(i, len));
            }
            i += len;
        }
        auto width = [em](const std::string& t) {
            if(static_cast<unsigned char>(t[0]) >= 0x80) {
                return em;
            }
            return static_cast<float>(t.size()) * em * 0.5f;    // 欧文の平均の字幅はおよそ半角
        };

        std::string out, line;
        float       lineWidth = 0.0f;
        for(const auto& t : tokens) {
            if(t == "\n") {
                out += line + "\n";
                line.clear();
                lineWidth = 0.0f;
                continue;
            }
            if(t == " " && line.empty()) {
                continue;    // 行頭の空白は捨てる
            }
            const float w = width(t);
            if(lineWidth + w > maxWidth && !line.empty() && t != " " && kNoStart.find(t) == std::string::npos) {
                while(!line.empty() && line.back() == ' ') {
                    line.pop_back();
                }
                out += line + "\n";
                line.clear();
                lineWidth = 0.0f;
            }
            line += t;
            lineWidth += w;
        }
        return out + line;
    }

    hlslpp::float4 Srgb(float r, float g, float b, float a) {
        return hlslpp::float4(std::pow(r, 2.2f), std::pow(g, 2.2f), std::pow(b, 2.2f), a);
    }

    std::vector<const char*> AllImagePaths() {
        using namespace Images;
        return {kPanelTitle.path, kPanelResult.path, kPanelSmall.path, kPanelOptions.path, kChip.path, kCharmOracle.path, kCharmThree.path, kCharmCeltic.path,
                kNameTagA.path,   kNameTagB.path,    kNameTagC.path,   kWaxSeal.path,     kVignette.path,   kSlipTwoChoice.path,
                kSlipHexagram.path, kSlipHorseshoe.path, kSlipHoroscope.path, kDust.path, kGlint.path, kSmoke.path, kSpark.path, kEmber.path};
    }

    const ImageSpec& NameTag(int i) {
        static const std::array<ImageSpec, 3> tags = {Images::kNameTagA, Images::kNameTagC, Images::kNameTagB};
        return tags[static_cast<size_t>(i) % tags.size()];
    }

    Tsukino::ECS::Entity Image(Tsukino::ECS::Scene& scene, const ImageSpec& image, const hlslpp::float2& topLeft, int sortOrder,
                               Tsukino::ECS::Entity parent, bool clickable, float scale) {
        auto e = CreateUIPanel(scene, topLeft, hlslpp::float2(image.width, image.height) * scale, hlslpp::float4(1, 1, 1, 1), parent, sortOrder,
                               clickable);
        auto& sprite         = scene.GetRegistry().GetComponent<SpriteComponent>(e);
        sprite.textureHandle = LoadAsset(scene, image.path);
        sprite.raycastTarget = clickable;
        return e;
    }

    Tsukino::ECS::Entity Label(Tsukino::ECS::Scene& scene, const std::string& text, const hlslpp::float2& position, TextStyle style,
                               Tsukino::ECS::Entity parent, int sortOrder, float maxWidth, float scale, HorizontalAlign align) {
        const StyleSpec spec = Spec(style);
        auto  e         = CreateUIText(scene, WrapText(text, maxWidth, style, scale), position, spec.color, parent, sortOrder, hlslpp::float2(0, 0), scale > 0.0f ? scale : spec.scale);
        auto& font      = scene.GetRegistry().GetComponent<FontComponent>(e);
        font.fontHandle = Tsukino::Asset::AssetRef(LoadAsset(scene, spec.bold ? kFontBold : kFontRegular));
        font.outlineColor    = spec.outline;
        font.outlineWidth    = spec.outlineWidth;
        font.maxWidth        = maxWidth > 0.0f ? maxWidth * 1.08f : 0.0f;    // 折り返しで足りないときだけ縮める
        font.horizontalAlign = align;
        return e;
    }

    Tsukino::ECS::Entity TagLabel(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity tag, const ImageSpec& image, float scale, const std::string& text,
                                  float textScale, int sortOrder) {
        // 名札の画像（gen_ui.py の make_name_tag）は上 4 割弱が紐、右 2 割が尖った端と穴。
        // 金の枠の内側（左 1 割強〜穴の手前）の中央に置き、枠や穴にかからない幅に収める
        const float w = image.width * scale;
        const float h = image.height * scale;
        auto        e = Label(scene, text, hlslpp::float2(w * 0.44f, h * 0.67f), TextStyle::Heading, tag, sortOrder, 0.0f, textScale, HorizontalAlign::Center);
        auto&       font  = scene.GetRegistry().GetComponent<FontComponent>(e);
        font.verticalAlign = VerticalAlign::Middle;
        font.maxWidth      = w * 0.5f;    // 長い名前は縮めて収める
        return e;
    }

    void DestroyTree(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity) {
        if(entity == entt::null) {
            return;
        }
        auto&                             registry = scene.GetRegistry();
        std::vector<Tsukino::ECS::Entity> children;
        for(auto e : registry.View<TransformComponent>()) {
            if(static_cast<Tsukino::ECS::Entity>(registry.GetComponent<TransformComponent>(e).parent) == entity) {
                children.push_back(e);
            }
        }
        for(auto child : children) {
            DestroyTree(scene, child);
        }
        scene.DestroyEntity(entity);
    }

    void Vignette(Tsukino::ECS::Scene& scene, int sortOrder) {
        auto e = Image(scene, Images::kVignette, hlslpp::float2(0, 0), sortOrder, entt::null, false, 2.0f);
        (void)e;
    }

}    // namespace Tarot::UI
