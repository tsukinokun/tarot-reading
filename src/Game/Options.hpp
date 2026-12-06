//----------------------------------------------------------------------------
//! @file   Options.hpp
//! @brief  設定（言語・音量・演出・画質・カメラの漂い）。ユーザー用のフォルダの Options.json に保存する
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/IO/CerealOptional.hpp>

#include <string>

namespace Tsukino::EngineIntegration {
    struct EngineContext;
}

namespace Tarot {

    //! 演出の強さです。
    enum class EffectsLevel : int {
        Full   = 0,    // 全部
        Subtle = 1,    // 粒を半分にし、大アルカナの柱を短く
        Off    = 2,    // 粒・きらめき・ブルームなし
    };

    //! 画質の選び方です。
    enum class QualityChoice : int {
        Auto   = 0,    // GPU に合わせてエンジンの推奨を使う
        High   = 1,
        Medium = 2,
        Low    = 3,
    };

    //! 設定です。
    struct Options {
        std::string language    = "ja";
        float       master      = 0.8f;    // 全体の音量（0〜1。スライダーの位置）
        float       bgm         = 0.7f;    // 音楽の音量（0〜1）
        int         effects     = static_cast<int>(EffectsLevel::Full);
        int         quality     = static_cast<int>(QualityChoice::Auto);
        bool        cameraDrift = true;    // カメラがごく小さく漂うか

        template <class Archive>
        void save(Archive& archive) const {
            archive(cereal::make_nvp("language", language), cereal::make_nvp("master", master), cereal::make_nvp("bgm", bgm),
                    cereal::make_nvp("effects", effects), cereal::make_nvp("quality", quality), cereal::make_nvp("cameraDrift", cameraDrift));
        }

        template <class Archive>
        void load(Archive& archive) {
            // 足りない項目があっても既定値のまま残りを読む
            Tsukino::IO::LoadOptional(archive, "language", language);
            Tsukino::IO::LoadOptional(archive, "master", master);
            Tsukino::IO::LoadOptional(archive, "bgm", bgm);
            Tsukino::IO::LoadOptional(archive, "effects", effects);
            Tsukino::IO::LoadOptional(archive, "quality", quality);
            Tsukino::IO::LoadOptional(archive, "cameraDrift", cameraDrift);
        }
    };

    //! 今の設定を返します（起動時に LoadOptions で読み込む）。
    Options& CurrentOptions();

    //! Options.json から読みます（無ければ・読めなければ既定値）。
    void LoadOptions();

    //! Options.json に書きます。
    void StoreOptions();

    //! 今の設定をエンジンに効かせます（言語・音量・画質）。
    void ApplyOptions(Tsukino::EngineIntegration::EngineContext& context);

    //! 今の演出の強さを返します。
    EffectsLevel CurrentEffects();

    //! 書いて読み戻せるかを確かめます（--test-options）。
    bool TestOptions();

}    // namespace Tarot
