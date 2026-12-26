# ParkWise Final Backend - File Storage Edition

No SQLite or external libraries are required.

## Compile in VS Code PowerShell
Open this folder in VS Code, then run:

g++ -std=c++11 main.cpp ParkingSystem.cpp Algorithms.cpp FileManager.cpp -o ParkWise.exe

Then run:

.\ParkWise.exe

A `data` folder is created automatically. It stores:
- slots.txt
- reservations.txt
- history.txt

## DAA components
- Greedy nearest-slot allocation: O(n)
- Merge Sort: O(n log n)
- Binary Search: O(log n)
- Priority Queue / Heap: O(log n) push/pop
- Dijkstra shortest path (adjacency matrix): O(V^2)

Storage is file-based persistent storage, not a database. Closing and reopening the program preserves slot state, reservations and history/revenue.
