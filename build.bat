@echo off
setlocal
echo === Building MeeterVirtualAudio (Release x64) ===
echo Requires Visual Studio 2022 + Windows Driver Kit (WDK) 10/11.
echo.

where msbuild >nul 2>&1
if %ERRORLEVEL% neq 0 (
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" (
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64
    ) else (
        echo [ERROR] MSBuild not found. Open Developer Command Prompt for VS 2022.
        exit /b 1
    )
)

msbuild "%~dp0MeeterVirtualAudio.sln" /p:Configuration=Release /p:Platform=x64 /p:SignMode=Off
if %ERRORLEVEL% neq 0 (
    echo [ERROR] Build failed. Make sure WDK is installed for VS 2022.
    exit /b %ERRORLEVEL%
)

echo.
echo [OK] Build complete. Check x64\Release\package\ for MeeterVirtualAudio.sys / .inf / .cat
endlocal
