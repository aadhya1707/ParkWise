# ParkWise V3 Visual Polish Pack

This pack is a safe visual upgrade for the already-working ParkWise V2 project.

## What V3 adds
- Modern dark glass/neon theme helper.
- Top-view car drawing instead of a `CAR` bubble.
- Proper parking-bay stripes.
- Selected-slot breathing glow.
- Greedy scan highlighting support.
- Layered neon Dijkstra route.
- Moving top-view car helper for the route.
- Cleaner road / entrance / exit drawing.

## Important
Your current V2 already has the working backend and screens. To avoid breaking that known-good build, copy these files into the V2 project:
- `ThemeV3.h`
- `V3Visuals.h`

Then include them at the top of `ParkWiseGUI.cpp`:

```cpp
#include "ThemeV3.h"
#include "V3Visuals.h"
```

Replace the old theme setup with:

```cpp
ThemeV3::Apply();
```

For each parking slot, replace the old rectangle/CAR-circle drawing with:

```cpp
V3Visuals::ParkingBay(draw, a, b, slotLabel,
    slots[i].occupied ? 1 : (slots[i].reserved ? 2 : 0),
    i == selectedSlot,
    i == scanSlot,
    pulse);
```

Replace the road rectangle with:

```cpp
V3Visuals::Road(draw, roadA, roadB);
```

For your existing route points:

```cpp
V3Visuals::NeonRoute(draw, routePoints, routePointCount, routeProgress);
ImVec2 car = V3Visuals::PointOnRoute(routePoints, routePointCount, routeProgress);
V3Visuals::CarTop(draw, car, 0.65f, V3Visuals::CYAN);
```

## Greedy scan timing
Use stages:
- stage 1: increment `scanSlot` every ~0.12 sec.
- stage 2: set `selectedSlot`, pulse for ~0.45 sec.
- stage 3: increase `routeProgress` from 0 to 1 over ~1.5 sec.
- stage 4: commit occupied state and save.

This deliberately keeps the already-working backend untouched.
