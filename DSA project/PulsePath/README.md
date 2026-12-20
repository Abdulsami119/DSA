# PulsePath: Emergency Ambulance Dispatch and Hospital Management System

A university Data Structures and Algorithms project in C++11. A dispatcher enters
emergencies on a city map. The system serves the most serious waiting case first,
sends the nearest free ambulance, takes the patient to the nearest hospital with a
free bed, and keeps finished cases in a searchable history.

## The five data structures (all written from scratch)

| Structure | File | Used for |
|---|---|---|
| Linked list | `include/LinkedList.h` | Road lists in the graph, status history of each case, routes |
| Binary heap | `include/Heap.h` | The waiting list (by severity, then arrival) and Dijkstra's priority queue |
| Hash table (separate chaining) | `include/HashTable.h` | Active cases, ambulances and hospitals by ID |
| AVL tree | `include/AVLTree.h` | Discharged-case history, sorted by ID |
| Weighted graph (adjacency list) | `include/Graph.h`, `src/Graph.cpp` | City roads and Dijkstra shortest paths |

No STL containers (`vector`, `list`, `map`, `queue` and so on) are used for these.

## Folder layout

```
PulsePath/
  include/   all headers (the four data-structure templates are header-only)
  src/       Graph.cpp, System.cpp, FileHandler.cpp, main.cpp (console), gui_main.cpp (SFML)
  data/      city_map.txt, ambulances.txt, hospitals.txt, cases.txt
  tests/     one test file per stage, plus test_main.cpp (the 14 edge cases)
  assets/    arial.ttf, front_ambulance.jpg (font and front-page image for the GUI)
  Makefile
```

## Requirements

- Windows with a C++17 MinGW or MSYS2 compiler.
- SFML 2.5.1 is required for the GUI.

## Build and run: console version

From the `PulsePath` folder in PowerShell:

```powershell
mingw32-make console
.\pulsepath.exe
```

Without make:

```powershell
g++ -std=c++11 -Wall -Wextra -Iinclude src\main.cpp src\FileHandler.cpp src\System.cpp src\Graph.cpp -o pulsepath.exe
```

Menu option 15 (Save) overwrites the data files. To try the program safely, use a copy:

```powershell
Copy-Item data data_demo -Recurse
.\pulsepath.exe data_demo
```

## Build and run: GUI version

1. Install SFML 2.5.1 and set `SFML_DIR` in the Makefile if it is not `C:\SFML-2.5.1`.
2. Copy `arial.ttf` from `C:\Windows\Fonts` into `assets`.
3. Keep the matching SFML DLLs and compiler runtime DLLs available on `PATH`.
4. Build with C++17:

The welcome screen and dispatch dashboard share a dark navy/slate visual system.
Rounded controls, emergency cards, resource status indicators, and the map frame
are drawn with SFML shapes; the existing navigation, graph, route colors, and
dispatch/delivery interactions remain in place.

```powershell
$env:Path = "C:\SFML-2.5.1\bin;" + $env:Path
g++ --version
mingw32-make gui
.\pulsepath_gui.exe data_demo
```

Without make:

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude -IC:\SFML-2.5.1\include src\gui_main.cpp src\FileHandler.cpp src\System.cpp src\Graph.cpp -o pulsepath_gui.exe -LC:\SFML-2.5.1\lib -lsfml-graphics -lsfml-window -lsfml-system
```

## Run the tests

```powershell
mingw32-make test
```

Each test prints `[PASS]` or `[FAIL]` lines and ends with a `Passed/Failed` count.
`tests/test_main.cpp` covers the core edge cases plus the full workflow
(35 checks). Run it alone with:

```powershell
g++ -std=c++11 -Wall -Wextra -Iinclude tests\test_main.cpp src\FileHandler.cpp src\System.cpp src\Graph.cpp -o test_main.exe
.\test_main.exe
```

Expected totals: stage 2a 24, 2b 18, 3a 16, 3b 15, stage 4 30, 5a 34, 5b 25, 5c 22, 6a 52, 6b 47, main 32.

## How the system works

1. **Add:** a new case is validated, stored in the hash table, and inserted into the heap.
2. **Dispatch:** the top heap entry is inspected without removing it. Dijkstra runs once
   from the patient's node. The nearest free ambulance and the nearest hospital with a free
   bed are chosen (ties go to the smaller ID). If either is missing or unreachable, nothing
   changes. Otherwise the case leaves the heap, the ambulance becomes busy, a bed is
   reserved, and the status becomes Dispatched.
3. **Delivered:** status Delivered, the ambulance becomes free and moves to the hospital.
4. **Discharge:** status Discharged, the bed is freed, and the case moves from the hash
   table into the AVL history tree.

In the GUI, the highest-priority waiting case shows a blue ambulance-to-patient route and
a green patient-to-hospital route. Dispatch changes those route colors to orange and red.
Patient icons use yellow, orange, and red for low, medium, and high/critical severity.
Each dispatched row has its own **Mark Delivered** action; delivery records the hospital
arrival time and keeps the existing ambulance animation.
The **Records** toolbar view groups active and discharged cases by hospital, searches
by exact case ID or patient name, opens full case details, and allows delivered patients
to be discharged without removing their records from the list.

Status order is always Waiting, Dispatched, Delivered, Discharged. Other transitions are rejected.

## Data file formats

All four files allow blank lines and `#` comment lines.

- `city_map.txt`: node count; one line per node `id name x y`; road count; one line per road `nodeA nodeB length`.
- `ambulances.txt`: count; one line per ambulance `id location free` (`free` is 1 or 0).
- `hospitals.txt`: count; one line per hospital `id location totalBeds availableBeds`.
- `cases.txt`: `nextArrivalNumber eventCounter`; case count; one line per case
  `id name type location severity status ambulanceId hospitalId sequence historyCount` followed by a `status eventNumber` pair per history entry and an optional hospital-arrival Unix timestamp. Older files without the timestamp remain supported.

A missing or damaged file is reported with the file name and line number, and the program does not start with partial data.

## Complexity summary

| Operation | Cost |
|---|---|
| Heap insert / remove top | O(log n) |
| Dijkstra with a binary heap | O((V + E) log V) |
| Hash table lookup / insert / delete | O(1) average |
| AVL insert / search / delete | O(log n) worst case |
| Linked-list insert at head or tail | O(1) |
| Edit or cancel a waiting case | O(n) to find it in the heap, then O(log n) to repair the order |

## Limits and simplifications

- Roads are two-way with equal length in both directions (no one-way roads).
- Dispatch computes the shortest path and animates the ambulance along the route in the GUI; status transitions (`Delivered`, `Discharged`) are triggered explicitly by the dispatcher.
- If the top-priority case cannot be dispatched, nothing is dispatched, even if a lower case could be.
- Patient names and emergency types are one word each (use `_` for spaces).