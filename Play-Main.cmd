@echo off
setlocal
set "GAME=%~dp0..\AGOT-test\unreal\Strand"
if not exist "%GAME%\Play-Tumbleton.cmd" (
    echo Missing the AGOT-test checkout of main.
    pause
    exit /b 1
)
pushd "%GAME%"
call Play-Tumbleton.cmd %*
popd
