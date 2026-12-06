//----------------------------------------------------------------------------
//! @file   AssetManifest.hpp
//! @brief  起動時に裏で読み込んでおく素材の一覧
//----------------------------------------------------------------------------
#pragma once
#include <string>
#include <vector>

namespace Tarot {

    //! 起動時に読み込む素材のパスを集めます（カード 78 枚・裏面・卓・UI 画像・粒子・書体・BGM）。
    //! パスはそれぞれの定義（CardData・Ornate の Images・Music の曲目など）から集め、書き漏らしが無いようにします。
    //! @return パスの一覧（存在しない物は含めない）。
    std::vector<std::string> CollectStartupAssets();

    //! 起動時の読み込みが済んだかを返します／記録します（済んだ後のフレームの引っかかりを調べるのに使う）。
    bool IsStartupLoaded();
    void MarkStartupLoaded();

}    // namespace Tarot
