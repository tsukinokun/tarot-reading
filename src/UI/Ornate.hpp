//----------------------------------------------------------------------------
//! @file   Ornate.hpp
//! @brief  事前生成した紙・札の画像と、明朝体の文字の置き方をまとめた部品
//! @detail 文字は必ず紙や札の画像の上に置き、書体・色・縁取りは TextStyle で揃える。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <hlsl++.h>

#include <string>
#include <vector>

namespace Tarot::UI {

    //! 文字の種類です。
    enum class TextStyle {
        Title,      // 褪せた金・太字・暗い縁取り（暗い所に直に置ける唯一の種類）
        Heading,    // 墨色・太字（紙の上の見出し）
        Body,       // 墨色・本文
        Whisper,    // 小さく薄い補足
        Seal,       // 封蝋の上の文字（淡い金・太字・暗い縁取り）
    };

    //! 事前生成した画像と、その元の大きさです。
    struct ImageSpec {
        const char* path;
        float       width;
        float       height;
    };

    namespace Images {
        inline constexpr ImageSpec kPanelTitle{"Assets/Textures/UI/panel_title.png", 554, 246};
        inline constexpr ImageSpec kPanelResult{"Assets/Textures/UI/panel_result.png", 460, 538};
        inline constexpr ImageSpec kPanelSmall{"Assets/Textures/UI/panel_small.png", 334, 190};
        inline constexpr ImageSpec kPanelOptions{"Assets/Textures/UI/panel_options.png", 756, 580};
        inline constexpr ImageSpec kChip{"Assets/Textures/UI/chip.png", 144, 66};
        inline constexpr ImageSpec kCharmOracle{"Assets/Textures/UI/charm_oracle.png", 230, 334};
        inline constexpr ImageSpec kCharmThree{"Assets/Textures/UI/charm_three.png", 268, 300};
        inline constexpr ImageSpec kCharmCeltic{"Assets/Textures/UI/charm_celtic.png", 244, 346};
        inline constexpr ImageSpec kNameTagA{"Assets/Textures/UI/name_tag_a.png", 196, 142};
        inline constexpr ImageSpec kNameTagB{"Assets/Textures/UI/name_tag_b.png", 200, 146};
        inline constexpr ImageSpec kNameTagC{"Assets/Textures/UI/name_tag_c.png", 194, 138};
        inline constexpr ImageSpec kWaxSeal{"Assets/Textures/UI/wax_seal.png", 136, 136};
        inline constexpr ImageSpec kVignette{"Assets/Textures/UI/vignette.png", 640, 360};
        inline constexpr ImageSpec kSlipTwoChoice{"Assets/Textures/UI/slip_twochoice.png", 180, 242};
        inline constexpr ImageSpec kSlipHexagram{"Assets/Textures/UI/slip_hexagram.png", 182, 234};
        inline constexpr ImageSpec kSlipHorseshoe{"Assets/Textures/UI/slip_horseshoe.png", 170, 240};
        inline constexpr ImageSpec kSlipHoroscope{"Assets/Textures/UI/slip_horoscope.png", 190, 240};
        inline constexpr ImageSpec kDust{"Assets/Textures/UI/dust.png", 32, 32};
        inline constexpr ImageSpec kGlint{"Assets/Textures/UI/glint.png", 272, 374};
        inline constexpr ImageSpec kSmoke{"Assets/Textures/UI/smoke.png", 160, 220};
        inline constexpr ImageSpec kSpark{"Assets/Textures/UI/spark.png", 64, 64};    // 粒子（四方に光の筋）
        inline constexpr ImageSpec kEmber{"Assets/Textures/UI/ember.png", 64, 64};    // 粒子（やわらかい火の粉）
    }    // namespace Images

    //! 事前生成した UI 画像と粒子の画像のパスをすべて返します（起動時の読み込みに使う）。
    std::vector<const char*> AllImagePaths();

    //! 名札の 3 種類のうち、i 番目に使う物を返します（並べたときに同じ形が続かないように）。
    const ImageSpec& NameTag(int i);

    //! 画像を置きます。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     image     画像。
    //! @param  [in]     topLeft   左上（親があれば親の左上から）。
    //! @param  [in]     sortOrder 前後（大きいほど手前）。
    //! @param  [in]     parent    親。
    //! @param  [in]     clickable クリックを受けるか。
    //! @param  [in]     scale     元の大きさに対する倍率。
    //! @return 画像のエンティティ。
    Tsukino::ECS::Entity Image(Tsukino::ECS::Scene& scene, const ImageSpec& image, const hlslpp::float2& topLeft, int sortOrder,
                               Tsukino::ECS::Entity parent = entt::null, bool clickable = false, float scale = 1.0f);

    //! 文字を置きます。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     text      文字（UTF-8）。
    //! @param  [in]     position  位置（align が Left なら左上、Center なら上辺の中央）。
    //! @param  [in]     style     種類。
    //! @param  [in]     parent    親。
    //! @param  [in]     sortOrder 前後（画像より大きくする）。
    //! @param  [in]     maxWidth  折り返す幅（0 なら折り返さない）。
    //! @param  [in]     scale     大きさ（0 なら種類ごとの既定）。
    //! @param  [in]     align     横の揃え。
    //! @return 文字のエンティティ。
    Tsukino::ECS::Entity Label(Tsukino::ECS::Scene& scene, const std::string& text, const hlslpp::float2& position, TextStyle style,
                               Tsukino::ECS::Entity parent = entt::null, int sortOrder = 30, float maxWidth = 0.0f, float scale = 0.0f,
                               Tsukino::BuiltIn::ECS::HorizontalAlign align = Tsukino::BuiltIn::ECS::HorizontalAlign::Left);

    //! 文字を幅に合わせて折り返します（エンジンの maxWidth は縮めて収めるだけなので自前で改行を入れる）。
    //! 行頭に句読点や閉じ括弧が来ないようにします。
    //! @param  [in] text     文字（UTF-8。もとの改行は残す）。
    //! @param  [in] maxWidth 幅（px）。
    //! @param  [in] style    種類。
    //! @param  [in] scale    大きさ（0 なら種類ごとの既定）。
    //! @return 改行を入れた文字。
    std::string WrapText(const std::string& text, float maxWidth, TextStyle style, float scale = 0.0f);

    //! 名札（NameTag の画像）の紙の部分に文字を置きます。紐の穴と尖った右端を避け、はみ出す長さなら縮めて収めます。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     tag       名札のエンティティ。
    //! @param  [in]     image     名札の画像。
    //! @param  [in]     scale     名札を置いた倍率。
    //! @param  [in]     text      文字。
    //! @param  [in]     textScale 文字の大きさ（収まらなければこれより小さくなる）。
    //! @param  [in]     sortOrder 前後（名札より大きくする）。
    //! @return 文字のエンティティ。
    Tsukino::ECS::Entity TagLabel(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity tag, const ImageSpec& image, float scale, const std::string& text,
                                  float textScale, int sortOrder);

    //! エンティティを子孫ごと消します（Scene::DestroyEntity は子を消さず、子は親を失って元の座標＝画面の左上などに残る）。
    //! @param  [in,out] scene  シーン。
    //! @param  [in]     entity 消すエンティティ。
    void DestroyTree(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity entity);

    //! 全画面に暗がり（ビネット）を重ねます。クリックは通します。
    //! @param  [in,out] scene     シーン。
    //! @param  [in]     sortOrder 前後。UI より奥（小さい値）に置くと、UI は暗くならない。
    void Vignette(Tsukino::ECS::Scene& scene, int sortOrder = 1);

    //! sRGB（見た目の色）を linear に直します。
    hlslpp::float4 Srgb(float r, float g, float b, float a = 1.0f);

}    // namespace Tarot::UI
