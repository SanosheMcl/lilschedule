@echo off
setlocal

set VCVARS="C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Auxiliary\Build\vcvarsall.bat"

if not exist %VCVARS% (
    echo [ERROR] vcvarsall.bat not found at expected path.
    echo Adjust the VCVARS variable in this file to match your VS installation.
    pause
    exit /b 1
)

call %VCVARS% x64

if not exist build mkdir build

cl ^
    /nologo /W3 /std:c++17 /EHsc /utf-8 ^
    /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX ^
    /Fo:build\ ^
    src\main.cpp src\TaskManager.cpp src\Notification.cpp src\AddTaskDialog.cpp ^
    /Fe:build\TimeManager.exe ^
    /link ^
    comctl32.lib shell32.lib winmm.lib user32.lib gdi32.lib ^
    /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup

if %ERRORLEVEL% == 0 (
    echo.
    echo [OK] Build successful: build\TimeManager.exe
) else (
    echo.
    echo [FAIL] Build failed with error %ERRORLEVEL%
)

pause
endlocal
