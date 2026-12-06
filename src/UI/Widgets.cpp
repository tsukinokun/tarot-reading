//----------------------------------------------------------------------------
//! @file   Widgets.cpp
//! @brief  設定の画面の部品の実装
//----------------------------------------------------------------------------
#include <UI/Widgets.hpp>

#include <UI/Ornate.hpp>
#include <UI/UIMotion.hpp>

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/PointerTargetComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Window.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>

namespace Tarot::UI {

    using namespace Tsukino::EngineIntegration;
    using namespace Tsukino::BuiltIn::ECS;

    namespace {
        constexpr float kChipScale = 0.8f;
        constexpr float kKnobScale = 0.34f;

        //! マウスの位置を UI の座標（1280×720）で返します。
        hlslpp::float2 MouseUI(Tsukino::ECS::Scene& scene) {
            auto& context = GetEngineContext(scene);
            int   x = 0, y = 0;
            context.inputSystem->GetMousePosition(&x, &y);
            return hlslpp::float2(x * 1280.0f / static_cast<float>(context.window->GetWidth()), y * 720.0f / static_cast<float>(context.window->GetHeight()));
        }
    }    // namespace

    void ChoiceRow::Create(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity parent, const hlslpp::float2& topLeft, const std::vector<std::string>& labels,
                           int selected, int seed) {
        m_selected      = selected;
        const float gap = Images::kChip.width * kChipScale - 4.0f;    // 札どうしをほぼ接して並べる
        for(size_t i = 0; i < labels.size(); ++i) {
            // 札ごとに高さを数 px ずらして、揃いすぎないようにする
            const hlslpp::float2 pos = topLeft + hlslpp::float2(gap * i, 3.0f * std::sin((seed + static_cast<int>(i)) * 2.3f));
            auto chip = Image(scene, Images::kChip, pos, 40 + static_cast<int>(i % 2), parent, true, kChipScale);
            auto text = Label(scene, labels[i], hlslpp::float2(Images::kChip.width * kChipScale * 0.5f, Images::kChip.height * kChipScale * 0.5f),
                              TextStyle::Heading, chip, 50, 0.0f, 0.4f, HorizontalAlign::Center);
            auto& font         = scene.GetRegistry().GetComponent<FontComponent>(text);
            font.verticalAlign = VerticalAlign::Middle;
            font.maxWidth      = Images::kChip.width * kChipScale - 26.0f;
            AddFloat(scene, chip, seed * 10 + static_cast<int>(i), true, 1.5f);
            m_chips.push_back(chip);
            m_labels.push_back(text);
        }
        Highlight(scene);
    }

    void ChoiceRow::Highlight(Tsukino::ECS::Scene& scene) {
        for(size_t i = 0; i < m_chips.size(); ++i) {
            auto& f     = scene.GetRegistry().GetComponent<UIFloatComponent>(m_chips[i]);
            const bool on = static_cast<int>(i) == m_selected;
            f.dim       = on ? 1.0f : 0.72f;    // 選んだ札だけ明るく
            f.hoverLift = on ? 9.0f : 5.0f;
            f.amplitude = on ? 2.4f : 1.2f;
            // 選んだ札は墨を濃く、ほかは薄く
            scene.GetRegistry().GetComponent<FontComponent>(m_labels[i]).color = on ? Srgb(0.42f, 0.2f, 0.05f) : Srgb(0.27f, 0.2f, 0.16f);
        }
    }

    bool ChoiceRow::Update(Tsukino::ECS::Scene& scene) {
        auto& registry = scene.GetRegistry();
        for(size_t i = 0; i < m_chips.size(); ++i) {
            if(registry.GetComponent<PointerTargetComponent>(m_chips[i]).clicked && static_cast<int>(i) != m_selected) {
                m_selected = static_cast<int>(i);
                UITweenUtility::Punch(registry, m_chips[i], 0.14f, 0.3f);
                Highlight(scene);
                return true;
            }
        }
        return false;
    }

    void Slider::Create(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity parent, const hlslpp::float2& topLeft, float width, float value) {
        m_parent = parent;
        m_origin = topLeft;
        m_width  = width;
        m_value  = std::clamp(value, 0.0f, 1.0f);
        // 薄い墨の線と、値までの濃い線
        CreateUIPanel(scene, topLeft - hlslpp::float2(0, 1.5f), hlslpp::float2(width, 3), Srgb(0.45f, 0.33f, 0.24f, 0.45f), parent, 40);
        m_fill  = CreateUIPanel(scene, topLeft - hlslpp::float2(0, 2.5f), hlslpp::float2(1, 5), Srgb(0.22f, 0.12f, 0.08f), parent, 41);
        m_knob  = Image(scene, Images::kWaxSeal, hlslpp::float2(0, 0), 45, parent, true, kKnobScale);
        m_label = Label(scene, "", topLeft + hlslpp::float2(width + 34.0f, -12.0f), TextStyle::Whisper, parent, 46, 0.0f, 0.4f);
        Place(scene);
    }

    void Slider::Place(Tsukino::ECS::Scene& scene) {
        auto&       registry = scene.GetRegistry();
        const float knob     = Images::kWaxSeal.width * kKnobScale;
        auto&       t        = registry.GetComponent<TransformComponent>(m_knob);
        t.position           = hlslpp::float3(float(m_origin.x) + m_width * m_value - knob * 0.5f, float(m_origin.y) - knob * 0.5f, 0.0f);
        t.dirty              = true;
        registry.GetComponent<UIRectComponent>(m_fill).size = hlslpp::float2(std::max(1.0f, m_width * m_value), 5.0f);
        registry.GetComponent<FontComponent>(m_label).text  = std::to_string(static_cast<int>(std::round(m_value * 100.0f)));
    }

    bool Slider::Update(Tsukino::ECS::Scene& scene, bool& released) {
        released       = false;
        auto& registry = scene.GetRegistry();
        auto& input    = *GetEngineContext(scene).inputSystem;
        const auto& parent = registry.GetComponent<TransformComponent>(m_parent);
        const hlslpp::float2 local = MouseUI(scene) - hlslpp::float2(float(parent.position.x), float(parent.position.y));

        // 線の上下 18px の帯か封蝋を押したら、つまむ
        if(input.IsKeyPressed(Tsukino::Input::KeyCode::LButton)) {
            const bool onLine = float(local.x) >= float(m_origin.x) - 14.0f && float(local.x) <= float(m_origin.x) + m_width + 14.0f &&
                                std::abs(float(local.y) - float(m_origin.y)) <= 18.0f;
            m_drag = onLine || registry.GetComponent<PointerTargetComponent>(m_knob).pressed;
        }
        if(!m_drag) {
            return false;
        }
        if(!input.IsKeyDown(Tsukino::Input::KeyCode::LButton)) {
            m_drag   = false;
            released = true;
            UITweenUtility::Punch(registry, m_knob, 0.15f, 0.3f);
            return false;
        }
        const float value = std::clamp((float(local.x) - float(m_origin.x)) / m_width, 0.0f, 1.0f);
        if(std::abs(value - m_value) < 0.001f) {
            return false;
        }
        m_value = value;
        Place(scene);
        return true;
    }

}    // namespace Tarot::UI
