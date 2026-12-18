# Examination Seating Arrangement System (C++17)

Console application that schedules exams, seats students so that **no two neighbours sit the same paper**,
assigns invigilators and tracks attendance. Built for CS-222 Data Structures & Algorithms.
All containers are written from scratch (no `std::vector`, `std::map`, ...). Only `std::string`, streams and `<chrono>` are used.

## Build & run
```
make          # or: g++ -std=c++17 -Iinclude src/*.cpp -o exam_seating
./exam_seating
```
Run it from the project folder (it reads and writes `data/`, `output/`, `logs/`).

| Role | Username | Password |
|---|---|---|
| Admin | `admin` | `admin123` |
| Invigilator | `inv1`, `inv2`, `inv3` | `inv123` |
| Student | roll number, e.g. `25SE001` | `student123` |

Quick demo as admin: **4 -> 1** (build schedule) -> **5 -> 2** (generate all seating) -> **5 -> 3** (view a room chart).

## Folder layout
```
include/  DataStructures.h  HashMap.h  Algorithms.h  ExamBST.h  ConflictGraph.h
          Models.h  ExamSystem.h  FileManager.h  Menus.h  Utils.h
src/      ExamSystem.cpp (business logic)  FileManager.cpp (files)  Menus.cpp (UI)  main.cpp
data/     courses.txt  students.txt  rooms.txt  (users.txt + seating.txt are created automatically)
```

## Where each DSA topic is used
| Topic | Where | Purpose | Complexity |
|---|---|---|---|
| Arrays | `students[]`, `courses[]`, `rooms[]`, `SeatGrid` (2-D) | main storage, room layout | index O(1) |
| Singly linked list | `Course::roster`, seat `assignments`, graph adjacency lists | dynamic class rosters | push O(1) |
| Doubly linked list | room / duty browsing (Next, Previous) | bidirectional navigation | step O(1) |
| Circular linked list | `invigilators` | round-robin duty allocation | turn O(1) |
| Stack (array) | `undoStack` | undo add / delete / generate | push, pop O(1) |
| Stack (linked) | `activityLog` | newest activity first | push, pop O(1) |
| Queue (linked) | per-course seating queues, `waiting[]` overflow list | FIFO seating, unseated students | O(1) |
| Queue (circular array) | check-in desk line | students arriving at the hall | O(1) |
| Recursion | merge sort, binary search, BST insert / remove / traversal / height | divide and conquer | see below |
| Sorting | merge (rolls), bubble (names), insertion (rooms, degree order) | lists and algorithms | O(n log n) / O(n^2) |
| Searching | linear vs recursive binary vs hash look-up | benchmark in admin menu 8 | O(n) / O(log n) / O(1) |
| Hash map | `studentIndex`, `userIndex`, `seatIndex` | login, seat lookup | avg O(1) |
| Tree (BST) | `ExamBST` keyed by slot, course | in-order = chronological timetable | O(log n) avg |
| Graph | `ConflictGraph` + Welsh-Powell colouring | courses sharing students never share a slot | O(V^2 + E) |
| File handling | `FileManager` | load / save all data, export charts | O(n) |
| Classes and nodes | `SNode`, `DNode`, `CNode`, `Entry`, `Node` templates | generic building blocks | - |

## The two core algorithms
**Exam scheduling (graph colouring).** Each course is a vertex. If any student takes two courses, those vertices get an edge.
Welsh-Powell colouring (highest degree first) gives each course a colour = exam slot, so clashing courses never sit in the same session.

**Seat allocation (greedy with constraints).** For each slot: build one queue per course, then fill rooms largest first, row by row.
For every seat pick the course with the most students still waiting that is *not* the course of the left or front neighbour;
if none qualifies the seat stays empty. A single-course slot automatically becomes a checkerboard. Students who do not fit go to the waiting queue.

## Feature list by role (summary)
- **Admin:** manage students / courses / rooms, build schedule, view clash graph and timetable, cancel exams, generate seating, view / export charts, duty roster, undo, activity log, reports, benchmark.
- **Invigilator:** duty roster, room charts (next / previous), check-in desk (queue) with wrong-room detection, attendance summary.
- **Student:** view own exam schedule with room, row and seat; change password.

## Known limitations (good talking points for the viva)
- After changing enrolments you must re-run scheduling and seating.
- Greedy seating is not guaranteed optimal (it may leave more empty seats than a perfect solution).
- Password hashing is an educational salted djb2, not production security.
- `ExamSystem` keeps its data members public for simplicity; a larger project would encapsulate them.
