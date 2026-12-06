//----------------------------------------------------------------------------
//! @file   Tuning.cpp
//! @brief  見せ方の調整値の読み込み
//----------------------------------------------------------------------------
#include <Game/Tuning.hpp>

#include <Tsukino/Core/IO/HotReloadable.hpp>
#include <Tsukino/Core/IO/JsonFile.hpp>

namespace Tarot {

    namespace {
        constexpr const char* kTuningPath = "Assets/Data/Tuning.json";
    }    // namespace

    const TarotTuning& Tuning() {
        static Tsukino::IO::HotReloadable<TarotTuning> tuning(
            Tsukino::Core::Path(kTuningPath), [](TarotTuning& value) { return Tsukino::IO::TryLoadJson(kTuningPath, "tuning", value); });
        return tuning.Get();
    }

}    // namespace Tarot
