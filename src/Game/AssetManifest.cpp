//----------------------------------------------------------------------------
//! @file   AssetManifest.cpp
//! @brief  起動時に裏で読み込んでおく素材の一覧の実装
//----------------------------------------------------------------------------
#include <Game/AssetManifest.hpp>

#include <Game/Music.hpp>
#include <Tarot/CardData.hpp>
#include <UI/Ornate.hpp>

#include <Tsukino/Core/IO/FileSystem.hpp>

namespace Tarot {

    namespace {
        bool g_loaded = false;
    }    // namespace

    bool IsStartupLoaded() {
        return g_loaded;
    }

    void MarkStartupLoaded() {
        g_loaded = true;
    }

    std::vector<std::string> CollectStartupAssets() {
        std::vector<std::string> paths;

        // カード（マテリアルが表の画像を引くが、画像そのものも積んで GPU へ送る）
        for(const auto& card : AllCards()) {
            paths.push_back(FaceMaterialPath(card));
            paths.push_back(std::string("Assets/Textures/Cards/") + card.id + ".jpg");
        }
        paths.push_back(kBackMaterialPath);
        paths.push_back("Assets/Textures/Cards/back.jpg");

        // 卓
        paths.push_back("Assets/Materials/Table.tmat");
        paths.push_back("Assets/Materials/TableFar.tmat");
        paths.push_back("Assets/Textures/Table/velvet.jpg");

        // UI 画像・粒子
        for(const char* path : UI::AllImagePaths()) {
            paths.push_back(path);
        }

        // 書体と BGM
        paths.push_back("Assets/Fonts/Mincho.dfont");
        paths.push_back("Assets/Fonts/MinchoBold.dfont");
        for(const auto& track : AllTracks()) {
            paths.push_back(track.path);
        }

        // 無い物は積まない（読み込みの失敗をログに残さないため。欠けは --check-assets で調べる）
        std::vector<std::string> existing;
        for(const auto& p : paths) {
            if(Tsukino::IO::FileSystem::Exists(Tsukino::Core::Path(p))) {
                existing.push_back(p);
            }
        }
        return existing;
    }

}    // namespace Tarot
