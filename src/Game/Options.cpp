//----------------------------------------------------------------------------
//! @file   Options.cpp
//! @brief  設定の実装
//----------------------------------------------------------------------------
#include <Game/Options.hpp>

#include <Game/Localization.hpp>
#include <Game/Music.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/IO/JsonFile.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/Renderer/RenderQuality.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <algorithm>

namespace Tarot {

    namespace {
        std::string OptionsPath() {
            return (Tsukino::IO::FileSystem::GetUserDataPath("Tsukino", "Tarot") / "Options.json").string();
        }

        Tsukino::Renderer::RenderQualityLevel QualityLevel(Tsukino::EngineIntegration::EngineContext& context, QualityChoice choice) {
            using Tsukino::Renderer::RenderQualityLevel;
            switch(choice) {
                case QualityChoice::High: return RenderQualityLevel::High;
                case QualityChoice::Medium: return RenderQualityLevel::Medium;
                case QualityChoice::Low: return RenderQualityLevel::Low;
                default: return Tsukino::Renderer::RecommendRenderQuality(context.renderer->GetAdapterInfo());
            }
        }
    }    // namespace

    Options& CurrentOptions() {
        static Options options;
        return options;
    }

    void LoadOptions() {
        Options options;
        if(Tsukino::IO::FileSystem::Exists(Tsukino::Core::Path(OptionsPath()))) {
            Tsukino::IO::TryLoadJson(OptionsPath(), "options", options);
        }
        options.master  = std::clamp(options.master, 0.0f, 1.0f);
        options.bgm     = std::clamp(options.bgm, 0.0f, 1.0f);
        options.effects = std::clamp(options.effects, 0, 2);
        options.quality = std::clamp(options.quality, 0, 3);
        CurrentOptions() = options;
    }

    void StoreOptions() {
        Tsukino::IO::TrySaveJson(OptionsPath(), "options", CurrentOptions());
    }

    void ApplyOptions(Tsukino::EngineIntegration::EngineContext& context) {
        const Options& o = CurrentOptions();
        SetLanguage(LanguageFromCode(o.language));
        SetMusicVolume(context, o.master, o.bgm);
        const auto level = QualityLevel(context, static_cast<QualityChoice>(o.quality));
        context.renderer->SetQuality(Tsukino::Renderer::GetRenderQualityPreset(level));
        Tsukino::Core::Log::Info(std::string("Options: lang=") + o.language + " quality=" + Tsukino::Renderer::GetRenderQualityName(level) +
                                 (o.quality == 0 ? " (auto)" : "") + " effects=" + std::to_string(o.effects));
    }

    EffectsLevel CurrentEffects() {
        return static_cast<EffectsLevel>(CurrentOptions().effects);
    }

    bool TestOptions() {
        const std::string path = (Tsukino::IO::FileSystem::GetUserDataPath("Tsukino", "Tarot") / "Options_test.json").string();
        Options written;
        written.language    = "en";
        written.master      = 0.25f;
        written.bgm         = 0.5f;
        written.effects     = 1;
        written.quality     = 3;
        written.cameraDrift = false;
        Options read;
        const bool io = Tsukino::IO::TrySaveJson(path, "options", written) && Tsukino::IO::TryLoadJson(path, "options", read);
        const bool ok = io && read.language == "en" && read.master == 0.25f && read.bgm == 0.5f && read.effects == 1 && read.quality == 3 &&
                        !read.cameraDrift;
        Tsukino::IO::FileSystem::WriteText(Tsukino::Core::Path(path), "");
        Tsukino::Core::Log::Info(std::string("test-options: ") + (ok ? "OK" : "NG"));
        return ok;
    }

}    // namespace Tarot
