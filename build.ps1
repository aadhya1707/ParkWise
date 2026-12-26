$ErrorActionPreference = "Stop"
$env:Path = "C:\winlibs\mingw64\bin;" + $env:Path
$gpp = "C:\winlibs\mingw64\bin\g++.exe"
if (!(Test-Path $gpp)) { Write-Host "WinLibs compiler not found at $gpp"; exit 1 }
& $gpp -std=c++17 main.cpp ParkWiseGUI.cpp Algorithms.cpp FileManager.cpp `
  imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp `
  imgui/backends/imgui_impl_win32.cpp imgui/backends/imgui_impl_opengl2.cpp `
  -I. -Iimgui -Iimgui/backends -lopengl32 -lgdi32 -limm32 -ldwmapi `
  -static-libgcc -static-libstdc++ -o ParkWise.exe
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Build successful. Run: .\ParkWise.exe"
