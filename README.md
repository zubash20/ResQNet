# ResQNet — Campus Emergency Dispatch and Routing System

> A console-based C++ Data Structures and Algorithms project that simulates emergency incident reporting, priority-based dispatch, unit allocation, and road-network routing.

## 1. Project overview

ResQNet is a campus emergency-response simulation. It models a network of locations connected by roads and manages emergency incidents and response units. When an incident is reported, the system records its type, location, severity, and report time. Incidents are processed according to severity, while the system searches for the nearest reachable and available unit of the required type.

The project demonstrates how core data structures and graph algorithms can be combined in one practical application. It is an educational simulation, not a live emergency-dispatch service.

## 2. Main objectives

- Record and manage fire, medical, road-accident, and security incidents.
- Give higher-severity incidents dispatch priority.
- Find the nearest reachable available unit using road travel times.
- Maintain unit availability and station-based rotation.
- Handle incidents when no suitable unit is available.
- Support road closures and connectivity checks.
- Preserve incident records between program runs.
- Generate response-time and station-performance reports.
- Demonstrate implementation of data structures without STL containers or algorithm functions.

## 3. Features

| Feature | Description |
|---|---|
| Incident reporting | Adds an incident with type, location, severity, and simulation time. |
| Priority dispatch | Selects the highest-severity pending incident; ties are resolved by earlier report time and then lower incident ID. |
| Unit matching | Fire → fire truck; medical and road accident → ambulance; security → police. |
| Nearest-unit selection | Uses Dijkstra's algorithm to find the closest station with an available suitable unit. |
| Waiting queue | Stores incidents when no suitable reachable unit is free. |
| Unit release | Marks a unit available again and returns it to its home station in the simulation. |
| Undo | Reverses the most recent supported report, dispatch, or release action. |
| Map management | Lists, adds, and renames locations; adds or edits roads. |
| Road closures | Temporarily closes a road or all roads touching a location; all roads can be reopened. |
| Search | Searches incidents by ID, units by ID, and locations by partial name. |
| Incident history | Browses incident history from newest to oldest and back. |
| Coverage | Uses BFS to display locations within a selected number of road-steps from a station. |
| Connectivity | Uses DFS to identify locations cut off by road closures. |
| Network plan | Uses Prim's algorithm to produce a minimum spanning tree of currently open roads, where connected. |
| Reports | Sorts response times, ranks stations by average response time, and filters incidents by a minimum response-time threshold. |
| File persistence | Loads map and unit data and saves incident data to text files. |

## 4. Data structures and algorithms

| Structure / algorithm | Where it is used | Purpose |
|---|---|---|
| Adjacency matrix | `graph.h` | Stores road travel times and closure status between locations. |
| Dijkstra's algorithm | `graph.h`, `dispatch.h` | Calculates shortest travel times from an incident location to all locations/stations. |
| Max-heap priority queue | `incident.h` | Selects the most urgent pending incident efficiently. |
| Linked queue | `common.h`, `dispatch.h` | Holds incidents waiting for a suitable unit. |
| AVL tree | `incident.h` | Stores incidents by ID and supports balanced searching and insertion. |
| Hash table with chaining | `unit.h` | Finds units by their unique IDs. |
| Singly linked list | `unit.h` | Stores the units assigned to each station. |
| Circular linked list | `unit.h` | Provides rotating unit selection at each station. |
| Doubly linked list | `history.h` | Maintains incident history in both directions. |
| Stack | `history.h` | Stores actions for undo functionality. |
| BFS | `graph.h` | Finds locations within a maximum number of road-steps. |
| DFS | `graph.h` | Checks network reachability after closures. |
| Prim's algorithm | `graph.h` | Builds a minimum spanning tree from open roads. |
| Insertion sort | `report.h` | Sorts incident response times from fastest to slowest. |
| Selection sort | `report.h` | Ranks stations by average response time. |
| Binary search (lower bound) | `report.h` | Finds incidents meeting a minimum response-time threshold. |

## 5. Incident workflow

1. The operator reports an incident and selects its category, location, and severity (1–5).
2. The system assigns an incident ID, records the simulation time, stores the incident in the AVL tree and adds it to the max-heap.
3. On dispatch, the highest-priority incident is removed from the heap.
4. The required unit category is determined from the incident type.
5. Dijkstra's algorithm calculates shortest travel times from the incident location across the currently open road network.
6. The system checks stations for the nearest reachable, available unit of the required category. Station rotation is used when selecting among units at the same station.
7. If a unit is found, it is marked busy and the incident is marked dispatched. Otherwise, the incident is placed in the waiting queue.
8. When a unit is released, the incident is marked resolved, the unit becomes available, and waiting incidents are returned to the priority heap for priority-based processing.

### Priority rule

Incidents are ordered by:
1. Higher severity first.
2. Earlier report time first when severity is equal.
3. Lower incident ID first when both severity and report time are equal.

## 6. Project structure

```text
ResQNet/
├── main.cpp        # Main menu and user interaction
├── common.h        # Shared constants, queue and input helpers
├── graph.h         # Campus graph and graph algorithms
├── incident.h      # Incident record, max-heap and AVL tree
├── unit.h          # Unit hash table and station linked lists
├── history.h       # History list and undo stack
├── dispatch.h      # Main system logic: report, dispatch, release and undo
├── report.h        # Sorting, binary search and report generation
├── files.h         # Loading and saving text-file data
├── locations.txt   # Location IDs, names and types
├── roads.txt       # Road endpoints and travel times
├── units.txt       # Unit IDs, categories and home stations
└── incidents.txt   # Created automatically to persist incident records
```

## 7. Requirements

- A C++ compiler / IDE, such as Dev-C++.
- The project uses standard headers including `iostream`, `fstream`, `string`, and `cstdlib`.
- No external libraries are required.
- Keep the `.h` and `.txt` data files in the same working directory as the compiled program.

## 8. Build and run

### Dev-C++

1. Extract the project folder.
2. Open `main.cpp` in Dev-C++.
3. Compile and run (the supplied project notes specify **F11**).
4. Keep `locations.txt`, `roads.txt`, and `units.txt` beside the executable / in the program's working directory.
5. Use the numbered menu and enter the requested values.

Do not compile header files separately. `main.cpp` includes the required project headers.

### Other C++ compilers

Compile `main.cpp` as the program entry point. Ensure the compiler's working directory contains the three required input files. The program creates or updates `incidents.txt` in that working directory.

## 9. Menu guide

| Menu option | Operation |
|---:|---|
| 1 | Map management |
| 2 | Rescue units |
| 3 | Report incident |
| 4 | Dispatch most urgent incident |
| 5 | Release a unit |
| 6 | Undo last supported action |
| 7 | Search |
| 8 | Browse history |
| 9 | Road closure / connectivity |
| 10 | Station coverage (BFS) |
| 11 | Network plan (Prim MST) |
| 12 | Reports |
| 13 | Advance simulation time |
| 0 | Exit |

## 10. Data-file formats

All records are pipe-separated (`|`). Keep the field order unchanged and do not place the pipe character inside names or IDs.

### `locations.txt`

```text
id|name|type
```

Location IDs must be consecutive, starting at 0. The current implementation supports up to 30 locations (`MAX_LOC`).

### `roads.txt`

```text
fromLocationId|toLocationId|travelTimeMinutes
```

Roads are treated as two-way. Travel time must be a positive integer.

### `units.txt`

```text
unitId|type|stationLocationId
```

Unit type codes: `0` ambulance, `1` fire truck, `2` police.

### `incidents.txt`

This file is generated by the program. Its first line stores the simulation clock and next incident ID; following lines store incident fields. It is safe to remove it to reset saved incident history before a fresh demonstration.

## 11. Sample data and important limitation

The included locations, roads, travel times, hospitals, and unit placements are **sample/demo data**. They are not verified real campus or emergency-service data. Replace `locations.txt`, `roads.txt`, and `units.txt` with approved, accurate project data if your submission requires a real campus map. After changing the map, remove the old `incidents.txt` so saved incident references do not point to outdated location IDs.

The program is a simulation for academic demonstration. It does not connect to emergency services, GPS, live traffic, dispatch radio, or real-time maps. Its travel-time estimates depend entirely on the manually supplied road data.

## 12. Demonstration scenario

The original project notes include this sample sequence (using the supplied sample map; remove `incidents.txt` first for a clean run):

- Show locations and units: `1`, then `2`, and choose list options.
- Report three fire incidents at different locations and severities.
- Dispatch repeatedly to observe that the highest-severity incident is handled first.
- Make available fire trucks busy, then release `FIRE1` to demonstrate waiting-incident requeueing.
- Use Undo and browse the history.
- Close a road and report an incident to observe route recalculation.
- Close the main gate/location, run connectivity check, then reopen all roads.
- Open Reports to see response-time ordering and station averages.

Use the menu prompts on screen; the sequence may need adjustment if the program already contains saved incidents or the sample data has been changed.

## 13. Known limitations

- The interface is text-based and menu-driven.
- The map and unit data are static text files; there is no graphical map editor.
- Travel times are fixed values and do not model live traffic or changing conditions.
- Road closures and undo history are in-memory and do not persist after program exit. Incident records are persisted in `incidents.txt`.
- Releasing a unit immediately returns it to its home station in the simulation; physical return travel is not modelled.
- The system supports a fixed maximum of 30 locations and a fixed maximum incident capacity defined in `common.h`.
- This project is not intended for operational emergency response.

## 14. Repository

**GitHub repository:** `ADD_YOUR_GITHUB_REPOSITORY_URL_HERE`

Replace the placeholder above after creating and pushing the repository. Do not submit the placeholder as if it were a working link.

## 15. Authors / course details

- **Project:** ResQNet — Campus Emergency Dispatch and Routing System
- **Course:** Data Structures and Algorithms
- **Language:** C++
- **IDE used in supplied project notes:** Dev-C++
- **Student name(s):** Add name(s)
- **Instructor:** Add instructor name
- **Institution / department:** Add institution and department
- **Submission date:** Add date

---

For questions about the implementation, start with `main.cpp` and follow the module references in the project structure above.
