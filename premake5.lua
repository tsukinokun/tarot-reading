----------------------------------------
-- Tarot のワークスペース定義
--
-- エンジンは External/TsukinoEngine に submodule として取り込んでいる。
-- 共通設定は tsukino.lua のヘルパーに任せ、ここへは書き写さない。
----------------------------------------
include "External/TsukinoEngine/Tools/premake/tsukino.lua"

workspace "Tarot"
    startproject "Tarot"
    location ".build"
    tsukino_workspace_defaults()

include "External/TsukinoEngine"

----------------------------------------
-- ゲーム本体
----------------------------------------
project "Tarot"
    location ".build/Tarot"
    kind "WindowedApp"
    language "C++"
    cppdialect "C++20"

    filter "action:vs*"
        buildoptions { "/permissive-" }
    filter {}

    targetdir ("bin/%{cfg.buildcfg}")
    objdir ("bin-int/%{cfg.buildcfg}")

    files { "src/**.cpp", "src/**.hpp" }
    includedirs { "src" }

    tsukino_link()
    -- exe とウィンドウのアイコン（Tools/gen_icon.py で描く）
    tsukino_icon("Assets/Icon/App.ico")
    tsukino_release_payload()

    -- Release は exe の隣が基準になるため、ゲームの Assets をコピーする
    filter "configurations:Release"
        postbuildcommands {
            "{COPYDIR} %{wks.location}/../Assets %{cfg.targetdir}/Assets",
        }
    filter {}
