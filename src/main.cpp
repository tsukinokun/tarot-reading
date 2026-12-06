//----------------------------------------------------------------------------
//! @file   main.cpp
//! @brief  タロット占いのエントリーポイント
//----------------------------------------------------------------------------
#include <Effects/Effects.hpp>
#include <Game/AssetManifest.hpp>
#include <Game/Localization.hpp>
#include <Game/Music.hpp>
#include <Game/Options.hpp>
#include <Scenes/GalleryScene.hpp>
#include <Scenes/HistoryScene.hpp>
#include <Scenes/LoadingScene.hpp>
#include <Scenes/OptionsScene.hpp>
#include <Scenes/ReadingScene.hpp>
#include <Scenes/TitleScene.hpp>
#include <Tarot/Deck.hpp>
#include <Tarot/History.hpp>

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/EngineIntegration.hpp>

#include <SDL3/SDL_main.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <string>

int main(int argc, char* argv[]) {
    Tsukino::Core::Log::SetLogFile("Logs/Tarot.log");

    // --frames=N : N フレームで終了する（人がいない動作確認用）
    // --check-assets / --test-deck / --test-history / --test-text / --test-options : 窓を出さずに確かめて終了する（結果はログ、失敗なら終了コード 1）
    // --spread=<key> : 占いの画面から始める（one three twochoice hexagram horseshoe celtic horoscope）
    // --daily : 今日の一枚から始める
    // --auto-flip / --focus : 配り終えたら自動でめくる／最後に 1 枚目を手に取る（撮影用）
    // --force-major : 配る札をすべて大アルカナにする（大アルカナの演出の撮影用）
    // --glint-hold : UI の光の帯を真ん中で止めて出したままにする（きらめきの撮影用）
    // --title-shuffle : タイトルを開いて少ししたら、山札を切って表の札を引き直す（撮影用）
    // --gallery / --history / --options : カード図鑑／占いの記録／設定から始める（--gallery --focus で 1 枚目を手に取って逆さにする）
    // --lang=ja|en / --effects=0..2 / --quality=0..3 : 設定をこの起動だけ上書きする（保存はしない）
    // どの画面から始めても、先に読み込み画面を通って素材を読んでおく
    Tarot::LoadOptions();
    int                   maxFrames = -1;
    enum class Start { Title, Reading, Gallery, History, Options } start = Start::Title;
    Tarot::ReadingOptions options;
    for(int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if(arg.rfind("--frames=", 0) == 0) {
            maxFrames = std::atoi(arg.c_str() + 9);
        } else if(arg.rfind("--spread=", 0) == 0) {
            if(Tarot::FindSpread(arg.substr(9), options.spread)) {
                start = Start::Reading;
            }
        } else if(arg == "--reading") {
            start = Start::Reading;
        } else if(arg == "--daily") {
            start         = Start::Reading;
            options.daily = true;
        } else if(arg == "--auto-flip") {
            start            = Start::Reading;
            options.autoFlip = true;
        } else if(arg == "--force-major") {
            options.forceMajor = true;
        } else if(arg == "--glint-hold") {
            Tarot::Fx::SetGlintHold(true);
        } else if(arg == "--title-shuffle") {
            Tarot::TitleScene::SetAutoShuffle(true);
        } else if(arg == "--gallery") {
            start = Start::Gallery;
        } else if(arg == "--history") {
            start = Start::History;
        } else if(arg == "--options") {
            start = Start::Options;
        } else if(arg == "--focus") {
            options.autoFocus = true;
        } else if(arg.rfind("--lang=", 0) == 0) {
            Tarot::CurrentOptions().language = arg.substr(7);
        } else if(arg.rfind("--effects=", 0) == 0) {
            Tarot::CurrentOptions().effects = std::atoi(arg.c_str() + 10);
        } else if(arg.rfind("--quality=", 0) == 0) {
            Tarot::CurrentOptions().quality = std::atoi(arg.c_str() + 10);
        } else if(arg == "--check-assets") {
            return Tarot::CheckAssetFiles() ? 0 : 1;
        } else if(arg == "--test-deck") {
            return Tarot::TestDeckDistribution(100000) ? 0 : 1;
        } else if(arg == "--test-history") {
            return Tarot::TestHistory() ? 0 : 1;
        } else if(arg == "--test-text") {
            return Tarot::TestText() ? 0 : 1;
        } else if(arg == "--test-options") {
            return Tarot::TestOptions() ? 0 : 1;
        }
    }

    Tsukino::EngineIntegration::EngineIntegration engine;
    if(!engine.Initialize(1280, 720, "Tarot")) {
        return EXIT_FAILURE;
    }
    auto&                                 context = engine.GetContext();
    Tsukino::EngineIntegration::EngineAPI api(context);
    Tarot::ApplyOptions(context);

    using Factory = Tarot::LoadingScene::SceneFactory;
    Factory next;
    switch(start) {
        case Start::Gallery: next = [&] { return std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>(std::make_unique<Tarot::GalleryScene>(options.autoFocus)); }; break;
        case Start::History: next = [] { return std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>(std::make_unique<Tarot::HistoryScene>()); }; break;
        case Start::Options: next = [] { return std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>(std::make_unique<Tarot::OptionsScene>()); }; break;
        case Start::Reading: next = [&] { return std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>(std::make_unique<Tarot::ReadingScene>(options)); }; break;
        default: next = [] { return std::unique_ptr<Tsukino::EngineIntegration::GameSceneBase>(std::make_unique<Tarot::TitleScene>()); }; break;
    }
    api.ChangeScene(std::make_unique<Tarot::LoadingScene>(next));

    auto  last     = std::chrono::steady_clock::now();
    int   frame    = 0;
    float maxDelta = 0.0f;    // 読み込みが済んでからの一番長いフレーム（引っかかりの確認用）
    while(api.ProcessMessages()) {
        auto        now = std::chrono::steady_clock::now();
        const float raw = std::chrono::duration<float>(now - last).count();
        float       dt  = std::min(raw, 1.0f / 15.0f);
        last            = now;
        if(Tarot::IsStartupLoaded()) {
            if(raw > maxDelta && frame > 0) {
                maxDelta = raw;
            }
            if(raw > 0.1f) {
                Tsukino::Core::Log::Warn("Frame spike: " + std::to_string(static_cast<int>(raw * 1000.0f)) + " ms");
            }
        }
        api.Update(dt);
        Tarot::UpdateMusic(context, dt);
        api.Render();
        if(maxFrames >= 0 && ++frame >= maxFrames) {
            break;
        }
    }
    Tsukino::Core::Log::Info("Tarot: max frame after loading " + std::to_string(static_cast<int>(maxDelta * 1000.0f)) + " ms");
    Tsukino::Core::Log::Info("Tarot: exit after " + std::to_string(frame) + " frames");
    return 0;
}
