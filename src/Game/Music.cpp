//----------------------------------------------------------------------------
//! @file   Music.cpp
//! @brief  画面をまたいで流れる BGM の実装
//----------------------------------------------------------------------------
#include <Game/Music.hpp>

#include <Tsukino/Audio/AudioManager.hpp>
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Audio/AudioAsset.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <algorithm>
#include <memory>

namespace Tarot {

    namespace {
        constexpr Tsukino::Audio::AudioBus kMusicBus   = 1;
        constexpr float                    kFadeOut    = 1.0f;    // 曲を替えるときに音を下げる時間（秒）
        constexpr float                    kFadeIn     = 1.6f;    // 新しい曲を上げる時間（秒）
        constexpr float                    kTrackLevel = 0.55f;   // 曲そのものの音量（静かに流す）

        //! 曲目（取得していない曲は AllTracks で外れる）。
        const MusicTrack kTracks[] = {
            {"Assets/Music/gymnopedie1.mp3", "Satie: Gymnopédie No.1"},
            {"Assets/Music/gymnopedie2.mp3", "Satie: Gymnopédie No.2"},
            {"Assets/Music/debussy_terrasse.mp3", "Debussy: La Terrasse des audiences du clair de lune"},
            {"Assets/Music/nocturne_op72_1.mp3", "Chopin: Nocturne Op.72 No.1"},
            {"Assets/Music/nocturne_op55_2.mp3", "Chopin: Nocturne Op.55 No.2"},
        };

        //! 曲の組ごとの曲目（前にある物ほど優先。無い曲は飛ばし、組が空なら全曲を回す）。
        std::vector<std::string> MoodPaths(MusicMood mood) {
            switch(mood) {
                case MusicMood::Title: return {"Assets/Music/gymnopedie1.mp3"};
                case MusicMood::Reading: return {"Assets/Music/gymnopedie2.mp3", "Assets/Music/debussy_terrasse.mp3"};
                case MusicMood::Quiet: return {"Assets/Music/nocturne_op72_1.mp3", "Assets/Music/nocturne_op55_2.mp3"};
            }
            return {};
        }

        struct State {
            bool                     hasMood = false;
            MusicMood                mood    = MusicMood::Title;
            std::vector<std::string> playlist;          // 今の組の曲（存在する物だけ）
            size_t                   index   = 0;       // 今の曲
            std::string              playing;           // 鳴らしている曲のパス
            std::string              next;              // 下げ終わったら鳴らす曲
            float                    fade    = 0.0f;    // 0〜1（バスの音量に掛ける）
            bool                     fadingOut = false;
            float                    gain      = 0.5f;  // 設定の音量（全体 × BGM）
        };

        State& St() {
            static State state;
            return state;
        }

        std::shared_ptr<Tsukino::Asset::AudioAsset> Asset(Tsukino::EngineIntegration::EngineContext& context, const std::string& path) {
            const auto handle = context.assetManager->Load(Tsukino::Core::Path(path));
            if(!handle.IsValid()) {
                return nullptr;
            }
            return std::dynamic_pointer_cast<Tsukino::Asset::AudioAsset>(context.assetManager->Get(handle));
        }

        void ApplyBus(Tsukino::EngineIntegration::EngineContext& context) {
            context.audioManager->SetBusVolume(kMusicBus, St().gain * St().fade);
        }

        void StartTrack(Tsukino::EngineIntegration::EngineContext& context, const std::string& path) {
            auto& s = St();
            if(auto asset = Asset(context, path)) {
                // 曲の終わりで次の曲へ送るため、ループはしない（1 曲だけの組は同じ曲をまた鳴らす）
                context.audioManager->Play(*asset, false, kTrackLevel, kMusicBus);
                s.playing = path;
                Tsukino::Core::Log::Info("Music: " + path);
            }
        }

        void StopCurrent(Tsukino::EngineIntegration::EngineContext& context) {
            auto& s = St();
            if(!s.playing.empty()) {
                if(auto asset = Asset(context, s.playing)) {
                    context.audioManager->Stop(*asset);
                }
                s.playing.clear();
            }
        }
    }    // namespace

    const std::vector<MusicTrack>& AllTracks() {
        static const std::vector<MusicTrack> tracks = [] {
            std::vector<MusicTrack> found;
            for(const auto& t : kTracks) {
                if(Tsukino::IO::FileSystem::Exists(Tsukino::Core::Path(t.path))) {
                    found.push_back(t);
                }
            }
            return found;
        }();
        return tracks;
    }

    void PlayMusic(Tsukino::EngineIntegration::EngineContext& context, MusicMood mood) {
        auto& s = St();
        if(s.hasMood && s.mood == mood) {
            return;    // 同じ組なら流し続ける
        }
        s.hasMood = true;
        s.mood    = mood;
        s.playlist.clear();
        for(const auto& path : MoodPaths(mood)) {
            if(Tsukino::IO::FileSystem::Exists(Tsukino::Core::Path(path))) {
                s.playlist.push_back(path);
            }
        }
        if(s.playlist.empty()) {
            for(const auto& t : AllTracks()) {
                s.playlist.push_back(t.path);
            }
        }
        if(s.playlist.empty()) {
            return;
        }
        s.index = 0;
        if(s.playing == s.playlist[0]) {
            return;    // 組は替わっても同じ曲ならそのまま
        }
        s.next = s.playlist[0];
        if(s.playing.empty()) {
            s.fade = 0.0f;
            StartTrack(context, s.next);
            s.next.clear();
            ApplyBus(context);
        } else {
            s.fadingOut = true;    // 下げてから替える
        }
    }

    void SetMusicVolume(Tsukino::EngineIntegration::EngineContext& context, float master, float bgm) {
        St().gain = (master * master) * (bgm * bgm);
        ApplyBus(context);
    }

    void UpdateMusic(Tsukino::EngineIntegration::EngineContext& context, float deltaTime) {
        auto& s = St();
        if(s.fadingOut) {
            s.fade = std::max(0.0f, s.fade - deltaTime / kFadeOut);
            if(s.fade <= 0.0f) {
                s.fadingOut = false;
                StopCurrent(context);
                StartTrack(context, s.next);
                s.next.clear();
            }
        } else if(!s.playing.empty()) {
            s.fade = std::min(1.0f, s.fade + deltaTime / kFadeIn);
            // 曲が終わったら組の次の曲へ
            if(auto asset = Asset(context, s.playing); asset && !context.audioManager->IsPlaying(*asset)) {
                s.index = (s.index + 1) % std::max<size_t>(s.playlist.size(), 1);
                s.fade  = 0.0f;
                StartTrack(context, s.playlist.empty() ? s.playing : s.playlist[s.index]);
            }
        }
        ApplyBus(context);
    }

}    // namespace Tarot
