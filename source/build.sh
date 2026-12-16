#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p out
(cd prototype && npm ci && npm run build)
node pack.mjs
if [ ! -e sdk/build/native/include/WebView2.h ]; then
  curl -fLsS 'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.2903.40/microsoft.web.webview2.1.0.2903.40.nupkg' -o sdk.zip
  unzip -qo sdk.zip -d sdk
fi
(cd native && zig rc /fo snow.res snow.rc)
zig cc -target x86_64-windows-gnu -municode -Wl,--subsystem,windows -O2 -Wall -Wno-unknown-pragmas -luuid -Inative -Isdk/build/native/include native/app.c native/snow.res -luser32 -lshell32 -lole32 -lgdi32 -ldwmapi -lshlwapi -lwtsapi32 -s -o out/SnowPause.exe
cp SnowPause.html sdk/build/native/x64/WebView2Loader.dll out/
cp -r ../licenses ../LICENSE ../使用说明.txt out/
