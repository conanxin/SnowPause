$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
New-Item -ItemType Directory -Path out -Force | Out-Null
Push-Location prototype
try {
  npm.cmd ci
  if ($LASTEXITCODE) { throw 'npm ci failed' }
  npm.cmd run build
  if ($LASTEXITCODE) { throw 'Vite build failed' }
} finally { Pop-Location }
node pack.mjs
if ($LASTEXITCODE) { throw 'HTML packing failed' }
if (-not (Test-Path 'sdk/build/native/include/WebView2.h')) {
  Invoke-WebRequest -Uri 'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.2903.40/microsoft.web.webview2.1.0.2903.40.nupkg' -OutFile sdk.zip -UseBasicParsing
  Expand-Archive -Path sdk.zip -DestinationPath sdk -Force
}
Push-Location native
try {
  zig rc /fo snow.res snow.rc
  if ($LASTEXITCODE) { throw 'Resource compilation failed' }
} finally { Pop-Location }
zig cc -target x86_64-windows-gnu -municode '-Wl,--subsystem,windows' -O2 -Wall -Wno-unknown-pragmas -luuid -Inative -Isdk/build/native/include native/app.c native/snow.res -luser32 -lshell32 -lole32 -lgdi32 -ldwmapi -lshlwapi -lwtsapi32 -s -o out/SnowPause.exe
if ($LASTEXITCODE) { throw 'Windows build failed' }
Copy-Item -Path SnowPause.html,sdk/build/native/x64/WebView2Loader.dll -Destination out/
Copy-Item -Path ../licenses -Recurse -Force -Destination out/

Copy-Item -Path ../LICENSE -Destination out/
Get-ChildItem -Path .. -Filter '*.txt' -File | Copy-Item -Destination out/
