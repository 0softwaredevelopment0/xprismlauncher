@echo off
rem Double-click launcher for the locally built XPrismLauncher.
rem
rem Why not just click install\prismlauncher.exe?
rem   * TEMP/TMP are redirected into the repo. Prism's single-instance lock prefers
rem     %TEMP%; if that path is not writable the launcher falls back to the data folder,
rem     but a writable TEMP keeps things predictable.
rem   * The build is portable: everything (instances, accounts, settings, logs) lives in
rem     install\UserData next to the exe, so it never touches %APPDATA% and the whole
rem     folder can be copied to another PC.
setlocal
set "ROOT=%~dp0"
set "TEMP=%ROOT%.tools\tmp"
set "TMP=%TEMP%"
if not exist "%TEMP%" mkdir "%TEMP%"
if not exist "%ROOT%install\prismlauncher.exe" (
    echo Build not found: %ROOT%install\prismlauncher.exe
    echo Run:  .\scripts\toolchain\build.ps1 -Install
    pause
    exit /b 1
)
start "" "%ROOT%install\prismlauncher.exe"
