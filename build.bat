@echo off
rem ---------------------------------------------------------------------------
rem Tarot build.
rem   build.bat            ... Debug
rem   build.bat Release    ... Release
rem
rem Prints nothing on success, only error lines on failure.
rem MSBuild lookup lives in the engine's Tools\premake\find-msbuild.cmd.
rem ---------------------------------------------------------------------------
setlocal

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Debug"

set "ROOT=%~dp0"
set "SLN=%ROOT%.build\Tarot.sln"
set "PREMAKE=%ROOT%External\TsukinoEngine\vendor\premake5.exe"

call "%ROOT%External\TsukinoEngine\Tools\premake\find-msbuild.cmd"

if not exist "%MSBUILD%" (
    echo build.bat: MSBuild not found. Install Visual Studio 2022 with the "Desktop development with C++" workload.
    exit /b 1
)

rem Regenerate every time so new source files are picked up.
pushd "%ROOT%"
"%PREMAKE%" vs2022 >nul 2>&1
set "PREMAKE_RESULT=%ERRORLEVEL%"
popd
if not "%PREMAKE_RESULT%"=="0" (
    echo build.bat: premake failed. Run "External\TsukinoEngine\vendor\premake5.exe vs2022" to see the details.
    exit /b 1
)

rem NuGet restore (premake emits packages.config, so RestorePackagesConfig is required).
if not exist "%ROOT%.build\packages" if not exist "%ROOT%packages" (
    "%MSBUILD%" "%SLN%" -t:restore -p:RestorePackagesConfig=true -p:Configuration=%CONFIG% -p:Platform=x64 -nologo -v:q -clp:"ErrorsOnly;NoSummary"
    if errorlevel 1 exit /b 1
)

"%MSBUILD%" "%SLN%" /p:Configuration=%CONFIG% /p:Platform=x64 /m /nologo /v:q /clp:"ErrorsOnly;NoSummary"
exit /b %ERRORLEVEL%
