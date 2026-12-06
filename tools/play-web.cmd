@echo off
rem Opens the Krinik-Retribution Entrance web build for a person (the owner's desktop shortcut).
rem Serves build/web-terrain on http://127.0.0.1:8000/ and opens it in the default browser,
rem which must support WebGPU (current Chrome or Edge on Windows).
rem Rebuild first when the code changed: node tools/build.mjs web-terrain <Entrance game.sav>
rem [NOT-TESTED] until the owner's first click; the server half is checked by curl in the session.
cd /d "%~dp0.."
if not exist "build\web-terrain\kr.wasm" (
  echo The web build is missing. Run: node tools/build.mjs web-terrain ^<Entrance game.sav^>
  pause
  exit /b 1
)
start "Krinik-Retribution web server (close to stop)" /min python -m http.server --bind 127.0.0.1 --directory build/web-terrain 8000
timeout /t 2 /nobreak >nul
start "" "http://127.0.0.1:8000/"
