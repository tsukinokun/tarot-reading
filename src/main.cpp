//----------------------------------------------------------------------------
//! @file   main.cpp
//! @brief  タロット占いのエントリーポイント
//----------------------------------------------------------------------------
#include <Scenes/GalleryScene.hpp>
#include <Scenes/HistoryScene.hpp>
#include <Scenes/ReadingScene.hpp>
#include <Scenes/TitleScene.hpp>
#include <Tarot/Deck.hpp>
#include <Tarot/History.hpp>

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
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
    // --check-assets / --test-deck / --test-history : 窓を出さずに確かめて終了する（結果はログ、失敗なら終了コード 1）
    // --spread=<key> : 占いの画面から始める（one three twochoice hexagram horseshoe celtic horoscope）
    // --daily : 今日の一枚から始める
    // --auto-flip / --focus : 配り終えたら自動でめくる／最後に 1 枚目を手に取る（撮影用）
    // --gallery / --history : カード図鑑／占いの記録から始める（--gallery --focus で 1 枚目を手に取って逆さにする）
    int                   maxFrames = -1;
    bool                  reading   = false;
    bool                  gallery   = false;
    bool                  history   = false;
    Tarot::ReadingOptions options;
    for(int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if(arg.rfind("--frames=", 0) == 0) {
            maxFrames = std::atoi(arg.c_str() + 9);
        } else if(arg.rfind("--spread=", 0) == 0) {
            reading = Tarot::FindSpread(arg.substr(9), options.spread);
        } else if(arg == "--reading") {
            reading = true;
        } else if(arg == "--daily") {
            reading       = true;
            options.daily = true;
        } else if(arg == "--auto-flip") {
            reading          = true;
            options.autoFlip = true;
        } else if(arg == "--gallery") {
            gallery = true;
        } else if(arg == "--history") {
            history = true;
        } else if(arg == "--focus") {
            options.autoFocus = true;
        } else if(arg == "--check-assets") {
            return Tarot::CheckAssetFiles() ? 0 : 1;
        } else if(arg == "--test-deck") {
            return Tarot::TestDeckDistribution(100000) ? 0 : 1;
        } else if(arg == "--test-history") {
            return Tarot::TestHistory() ? 0 : 1;
        }
    }

    Tsukino::EngineIntegration::EngineIntegration engine;
    if(!engine.Initialize(1280, 720, "Tarot")) {
        return EXIT_FAILURE;
    }
    Tsukino::EngineIntegration::EngineAPI api(engine.GetContext());
    if(gallery) {
        api.ChangeScene(std::make_unique<Tarot::GalleryScene>(options.autoFocus));
    } else if(history) {
        api.ChangeScene(std::make_unique<Tarot::HistoryScene>());
    } else if(reading) {
        api.ChangeScene(std::make_unique<Tarot::ReadingScene>(options));
    } else {
        api.ChangeScene(std::make_unique<Tarot::TitleScene>());
    }

    auto last  = std::chrono::steady_clock::now();
    int  frame = 0;
    while(api.ProcessMessages()) {
        auto  now = std::chrono::steady_clock::now();
        float dt  = std::min(std::chrono::duration<float>(now - last).count(), 1.0f / 15.0f);
        last      = now;
        api.Update(dt);
        api.Render();
        if(maxFrames >= 0 && ++frame >= maxFrames) {
            break;
        }
    }
    Tsukino::Core::Log::Info("Tarot: exit after " + std::to_string(frame) + " frames");
    return 0;
}
