@echo off
rem ---------------------------------------------------------------------------
rem Regenerate the Visual Studio solution and open it.
rem   open.bat
rem ---------------------------------------------------------------------------
setlocal

set "ROOT=%~dp0"
set "SLN=%ROOT%.build\Tarot.sln"
set "PREMAKE=%ROOT%External\TsukinoEngine\vendor\premake5.exe"

rem Regenerate every time so new source files show up in the solution.
pushd "%ROOT%"
"%PREMAKE%" vs2022 >nul 2>&1
set "PREMAKE_RESULT=%ERRORLEVEL%"
popd
if not "%PREMAKE_RESULT%"=="0" (
    echo open.bat: premake failed. Run "External\TsukinoEngine\vendor\premake5.exe vs2022" to see the details.
    pause
    exit /b 1
)

start "" "%SLN%"
exit /b 0
