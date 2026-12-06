//----------------------------------------------------------------------------
//! @file   Music.hpp
//! @brief  画面をまたいで流れる BGM（クラシックのピアノ曲）
//! @detail 画面ごとに曲の組を決め、同じ曲なら流し続ける。替えるときは BGM のバスの音量を下げてから替える。
//----------------------------------------------------------------------------
#pragma once
#include <string>
#include <vector>

namespace Tsukino::EngineIntegration {
    struct EngineContext;
}

namespace Tarot {

    //! 曲の組（画面ごと）です。
    enum class MusicMood {
        Title,      // タイトル・設定
        Reading,    // 占い
        Quiet,      // 図鑑・記録
    };

    //! 1 曲です。
    struct MusicTrack {
        const char* path;     // Assets/Music/...
        const char* title;    // 曲名（ログ・クレジット用）
    };

    //! すべての曲（無いファイルは除く）。
    const std::vector<MusicTrack>& AllTracks();

    //! 画面の曲の組を決めます。同じ組の曲が流れていれば何もしません。組に曲が複数あれば順に回します。
    //! @param  [in,out] context エンジン。
    //! @param  [in]     mood    曲の組。
    void PlayMusic(Tsukino::EngineIntegration::EngineContext& context, MusicMood mood);

    //! 音量を設定します（全体 × BGM。スライダーの位置は 2 乗して耳の感じ方に近づける）。
    //! @param  [in,out] context エンジン。
    //! @param  [in]     master  全体の音量（0〜1）。
    //! @param  [in]     bgm     BGM の音量（0〜1）。
    void SetMusicVolume(Tsukino::EngineIntegration::EngineContext& context, float master, float bgm);

    //! 毎フレーム呼び、曲の替わり目の音量の上げ下げと、曲の終わりでの次の曲への送りを進めます。
    //! @param  [in,out] context   エンジン。
    //! @param  [in]     deltaTime 経過時間（秒）。
    void UpdateMusic(Tsukino::EngineIntegration::EngineContext& context, float deltaTime);

}    // namespace Tarot
