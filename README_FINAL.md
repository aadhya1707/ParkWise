# ParkWise Final GUI

## What is included
- Dark neon Dear ImGui desktop dashboard
- Live P1-P12 parking map
- Greedy nearest-slot allocation
- Dijkstra route + animated neon route/car marker
- Reservations and cancellation
- Vehicle exit + fee calculation
- Persistent history/revenue using file storage
- Merge Sort, Binary Search and Priority Queue demo screen
- Portfolio-ready UI (no jury-specific labels)

## One required third-party folder
Keep your existing latest Dear ImGui folder at `imgui/` in this project. It must contain `imgui.cpp`, `imgui.h`, and `backends/imgui_impl_win32.cpp`, `backends/imgui_impl_opengl2.cpp`.

## Build
Open PowerShell in the project folder and run:

    powershell -ExecutionPolicy Bypass -File .\build.ps1

Then:

    .\ParkWise.exe

If a new terminal cannot find WinLibs DLLs while running, run first:

    $env:Path = "C:\winlibs\mingw64\bin;" + $env:Path

## Data
`data/slots.txt`, `data/reservations.txt`, and `data/history.txt` are created/updated automatically.
