#include "Menus.h"
#include "Utils.h"
#include "Algorithms.h"
#include "FileManager.h"
#include <iostream>
#include <chrono>
#include <cstdlib>
using namespace std;
using Utils::ask;
using Utils::askInt;
using Utils::padRight;

// small UI helpers
static void banner(const string &t)
{
    cout << "\n==============================================================\n  " << t
         << "\n==============================================================\n";
}
static void pressEnter() { ask("\n[Press Enter to continue] "); }

static void printStudents(ExamSystem &sys, Student **arr, int n)
{
    cout << padRight("Roll", 10) << padRight("Name", 22) << padRight("Dept", 7) << "Courses\n"
         << string(66, '-') << "\n";
    for (int i = 0; i < n; ++i)
    {
        cout << padRight(arr[i]->roll, 10) << padRight(arr[i]->name, 22) << padRight(arr[i]->dept, 7);
        for (int j = 0; j < arr[i]->courseCount; ++j)
            cout << (j ? ", " : "") << sys.courses[arr[i]->courseIdx[j]].code;
        cout << "\n";
    }
    cout << "(" << n << " student" << (n == 1 ? "" : "s") << ")\n";
}

static int pickSlot(ExamSystem &sys)
{
    int n = sys.slotCount();
    if (n == 0)
    {
        cout << "No exams scheduled yet. Build the schedule first.\n";
        return -1;
    }
    for (int s = 0; s < n; ++s)
    {
        cout << "  " << s + 1 << ". " << Utils::slotLabel(s) << " :";
        for (int c = 0; c < sys.courseCount; ++c)
            if (sys.courses[c].slot == s)
                cout << " " << sys.courses[c].code;
        cout << "\n";
    }
    return askInt("Select slot: ", 1, n) - 1;
}

static int pickCourse(ExamSystem &sys)
{
    cout << "Courses:";
    for (int c = 0; c < sys.courseCount; ++c)
        cout << " " << sys.courses[c].code;
    cout << "\n";
    int c = sys.findCourse(ask("Course code: "));
    if (c < 0)
        cout << "Unknown course.\n";
    return c;
}

// Lists rooms that hold students in a slot and lets the user choose one. Returns room index or -1.
static int pickUsedRoom(ExamSystem &sys, int slot)
{
    int idx[MAX_ROOMS], n = 0;
    for (int r = 0; r < sys.roomCount; ++r)
        if (sys.roomUsed[slot][r])
            idx[n++] = r;
    if (n == 0)
    {
        cout << "Seating has not been generated for this slot.\n";
        return -1;
    }
    for (int i = 0; i < n; ++i)
        cout << "  " << i + 1 << ". " << sys.rooms[idx[i]].id << "\n";
    return idx[askInt("Select room: ", 1, n) - 1];
}

// ADMIN: students
static void adminStudents(ExamSystem &sys)
{
    while (true)
    {
        banner("STUDENT MANAGEMENT");
        cout << "1. Add student\n2. Delete student\n3. Search by roll no (HashMap, O(1))\n"
                "4. Search by roll no (recursive binary search, O(log n))\n"
                "5. List sorted by roll no (Merge sort)\n6. List sorted by name (Bubble sort)\n0. Back\n";
        int ch = askInt("Choice: ", 0, 6);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            string roll = Utils::upper(ask("Roll no (e.g. 25SE017): ")), name = ask("Full name: "), dept = ask("Department: ");
            cout << "Available courses:";
            for (int c = 0; c < sys.courseCount; ++c)
                cout << " " << sys.courses[c].code;
            cout << "\n";
            string line = ask("Courses (comma separated, e.g. CS222,CS232): "), codes[MAX_ENROLL + 1], err;
            int n = line.empty() ? 0 : Utils::split(line, ',', codes, MAX_ENROLL + 1);
            if (sys.addStudent(roll, name, dept, codes, n, true, err))
            {
                FileManager::saveAll(sys);
                cout << "Student added (login = roll no, default password student123).\n"
                        "Note: re-run scheduling and seating if the exam schedule already exists.\n";
            }
            else
                cout << "Error: " << err << "\n";
        }
        else if (ch == 2)
        {
            string roll = ask("Roll no to delete: ");
            Student *s = sys.findStudent(roll);
            if (!s)
                cout << "Student not found.\n";
            else if (Utils::upper(ask("Delete " + s->name + "? (y/n): ")) == "Y")
            {
                sys.deleteStudent(roll, true);
                FileManager::saveAll(sys);
                cout << "Deleted. You can undo this from the Undo menu.\n";
            }
        }
        else if (ch == 3)
        {
            Student *s = sys.findStudent(ask("Roll no: "));
            if (s)
                printStudents(sys, &s, 1);
            else
                cout << "Not found.\n";
        }
        else if (ch == 4)
        {
            Student **arr = new Student *[sys.studentCount];
            for (int i = 0; i < sys.studentCount; ++i)
                arr[i] = sys.students[i];
            Algo::mergeSort(arr, sys.studentCount, [](Student *a, Student *b)
                            { return a->roll < b->roll; });
            string key = Utils::upper(ask("Roll no: "));
            int pos = Algo::binarySearchRec(arr, 0, sys.studentCount - 1, key, [](Student *s)
                                            { return s->roll; });
            if (pos >= 0)
            {
                cout << "Found at sorted position " << pos + 1 << ":\n";
                printStudents(sys, &arr[pos], 1);
            }
            else
                cout << "Not found.\n";
            delete[] arr;
        }
        else
        {
            Student **arr = new Student *[sys.studentCount];
            for (int i = 0; i < sys.studentCount; ++i)
                arr[i] = sys.students[i];
            if (ch == 5)
                Algo::mergeSort(arr, sys.studentCount, [](Student *a, Student *b)
                                { return a->roll < b->roll; });
            else
                Algo::bubbleSort(arr, sys.studentCount, [](Student *a, Student *b)
                                 { return a->name < b->name; });
            printStudents(sys, arr, sys.studentCount);
            delete[] arr;
        }
        pressEnter();
    }
}

// ADMIN: courses & rooms
static void adminCourses(ExamSystem &sys)
{
    while (true)
    {
        banner("COURSE MANAGEMENT");
        cout << "1. Add course\n2. Enrol an existing student in a course\n3. List courses\n4. Show class roster (linked list)\n0. Back\n";
        int ch = askInt("Choice: ", 0, 4);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            string code = ask("Course code: "), title = ask("Title: ");
            if (sys.addCourse(code, title) >= 0)
            {
                FileManager::saveAll(sys);
                cout << "Course added.\n";
            }
            else
                cout << "Could not add course (duplicate code or capacity reached).\n";
        }
        else if (ch == 2)
        {
            Student *s = sys.findStudent(ask("Student roll no: "));
            if (!s)
                cout << "Student not found.\n";
            else
            {
                int c = pickCourse(sys);
                string err;
                if (c >= 0)
                {
                    if (sys.enrollStudent(s, c, err))
                    {
                        FileManager::saveAll(sys);
                        cout << "Enrolled. Re-run scheduling to refresh clashes.\n";
                    }
                    else
                        cout << "Error: " << err << "\n";
                }
            }
        }
        else if (ch == 3)
        {
            cout << padRight("Code", 8) << padRight("Title", 34) << padRight("Students", 10) << "Slot\n"
                 << string(70, '-') << "\n";
            for (int c = 0; c < sys.courseCount; ++c)
                cout << padRight(sys.courses[c].code, 8) << padRight(sys.courses[c].title, 34)
                     << padRight(to_string(sys.courses[c].roster.size()), 10)
                     << (sys.courses[c].slot < 0 ? "not scheduled" : Utils::slotLabel(sys.courses[c].slot)) << "\n";
        }
        else
        {
            int c = pickCourse(sys);
            if (c >= 0)
            {
                cout << "Roster of " << sys.courses[c].code << " (" << sys.courses[c].roster.size() << " students):\n";
                for (SNode<Student *> *p = sys.courses[c].roster.first(); p; p = p->next)
                    cout << "  " << p->data->roll << "  " << p->data->name << "\n";
            }
        }
        pressEnter();
    }
}

static void adminRooms(ExamSystem &sys)
{
    while (true)
    {
        banner("ROOM MANAGEMENT");
        cout << "1. Add room\n2. List rooms by capacity (Insertion sort)\n0. Back\n";
        int ch = askInt("Choice: ", 0, 2);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            string id = ask("Room id (e.g. R-301): ");
            int rows = askInt("Rows (1-10): ", 1, MAX_ROWS), cols = askInt("Columns (1-10): ", 1, MAX_COLS);
            string block = ask("Block: ");
            if (sys.addRoom(id, rows, cols, block))
            {
                FileManager::saveAll(sys);
                cout << "Room added.\n";
            }
            else
                cout << "Could not add room (duplicate id or capacity reached).\n";
        }
        else
        {
            int order[MAX_ROOMS];
            sys.roomOrderByCapacity(order);
            cout << padRight("Room", 10) << padRight("Block", 8) << padRight("Layout", 10) << "Seats\n"
                 << string(40, '-') << "\n";
            for (int i = 0; i < sys.roomCount; ++i)
            {
                const Room &r = sys.rooms[order[i]];
                cout << padRight(r.id, 10) << padRight(r.block, 8) << padRight(to_string(r.rows) + "x" + to_string(r.cols), 10) << r.capacity() << "\n";
            }
        }
        pressEnter();
    }
}

// ADMIN: scheduling
static void adminScheduling(ExamSystem &sys)
{
    while (true)
    {
        banner("EXAM SCHEDULING (graph colouring + BST)");
        cout << "1. Build / rebuild schedule\n2. Show course clash graph\n3. View timetable (BST in-order traversal)\n4. Cancel an exam\n0. Back\n";
        int ch = askInt("Choice: ", 0, 4);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            string msg;
            int slots = sys.buildSchedule(msg);
            cout << msg << "\n";
            if (slots > 0)
            {
                FileManager::saveAll(sys);
                cout << "Any existing seating plans were cleared and must be regenerated.\n";
            }
        }
        else if (ch == 2)
        {
            ConflictGraph g;
            sys.buildConflictGraph(g);
            cout << "Two courses are connected when at least one student takes both.\n\n";
            for (int c = 0; c < sys.courseCount; ++c)
            {
                cout << "  " << padRight(sys.courses[c].code, 7) << "(degree " << g.degree(c) << ") -> ";
                for (SNode<int> *p = g.neighbors(c).first(); p; p = p->next)
                    cout << sys.courses[p->data].code << " ";
                cout << "\n";
            }
        }
        else if (ch == 3)
        {
            if (sys.timetable.size() == 0)
                cout << "Timetable is empty.\n";
            else
            {
                cout << padRight("Session", 32) << padRight("Course", 8) << padRight("Title", 32) << "Students\n"
                     << string(80, '-') << "\n";
                sys.timetable.inorder([&](const Exam &e)
                                      { cout << padRight(Utils::slotLabel(e.slot), 32) << padRight(sys.courses[e.courseIdx].code, 8)
                                             << padRight(sys.courses[e.courseIdx].title, 32) << sys.courses[e.courseIdx].roster.size() << "\n"; });
                cout << "\n(BST holds " << sys.timetable.size() << " exams, height " << sys.timetable.height() << ")\n";
            }
        }
        else
        {
            int c = pickCourse(sys);
            if (c >= 0)
                cout << (sys.cancelExam(c) ? "Exam cancelled and its seats released.\n" : "That course has no scheduled exam.\n");
            FileManager::saveAll(sys);
        }
        pressEnter();
    }
}

// ADMIN: seating
static void printGenerateResult(ExamSystem &sys, int slot, int seated)
{
    if (seated < 0)
    {
        cout << "  " << Utils::slotLabel(slot) << ": no students to seat.\n";
        return;
    }
    cout << "  " << Utils::slotLabel(slot) << ": " << seated << " seated, " << sys.waiting[slot].size() << " waiting, "
         << sys.countConflicts(slot) << " same-course neighbour conflicts.\n";
}

static void browseRooms(ExamSystem &sys, int slot)
{
    DoublyLinkedList<int> list; // doubly linked list = Next / Previous navigation
    for (int r = 0; r < sys.roomCount; ++r)
        if (sys.roomUsed[slot][r])
            list.pushBack(r);
    if (list.empty())
    {
        cout << "Seating has not been generated for this slot.\n";
        return;
    }
    while (true)
    {
        cout << "\n"
             << sys.renderRoomChart(slot, list.current()) << "\nRoom " << list.position() + 1 << " of " << list.size() << "\n";
        string c = Utils::upper(ask("[N]ext  [P]revious  [Q]uit: "));
        if (c == "N")
        {
            if (!list.moveNext())
                cout << "Already at the last room.\n";
        }
        else if (c == "P")
        {
            if (!list.movePrev())
                cout << "Already at the first room.\n";
        }
        else if (c == "Q")
            return;
    }
}

static void adminSeating(ExamSystem &sys)
{
    while (true)
    {
        banner("SEATING PLANS");
        cout << "1. Generate seating for one slot\n2. Generate seating for ALL slots\n3. View a room chart\n"
                "4. Browse room charts (next / previous)\n5. Waiting list (students without a seat)\n"
                "6. Invigilator duty roster\n7. Export room charts to files\n0. Back\n";
        int ch = askInt("Choice: ", 0, 7);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            int s = pickSlot(sys);
            if (s >= 0)
            {
                printGenerateResult(sys, s, sys.generateSeating(s, true));
                FileManager::saveAll(sys);
            }
        }
        else if (ch == 2)
        {
            if (sys.slotCount() == 0)
                cout << "No exams scheduled yet. Build the schedule first.\n";
            for (int s = 0; s < sys.slotCount(); ++s)
                printGenerateResult(sys, s, sys.generateSeating(s, true));
            FileManager::saveAll(sys);
        }
        else if (ch == 3)
        {
            int s = pickSlot(sys);
            if (s >= 0)
            {
                int r = pickUsedRoom(sys, s);
                if (r >= 0)
                    cout << "\n"
                         << sys.renderRoomChart(s, r);
            }
        }
        else if (ch == 4)
        {
            int s = pickSlot(sys);
            if (s >= 0)
                browseRooms(sys, s);
        }
        else if (ch == 5)
        {
            int s = pickSlot(sys);
            if (s >= 0)
            {
                if (sys.waiting[s].empty())
                    cout << "Everybody has a seat.\n";
                else
                {
                    cout << sys.waiting[s].size() << " student(s) waiting (add a room, then regenerate):\n";
                    sys.waiting[s].forEach([&](const Unseated &u)
                                           { cout << "  " << u.student->roll << "  " << u.student->name << "  [" << sys.courses[u.courseIdx].code << "]\n"; });
                }
            }
        }
        else if (ch == 6)
        {
            cout << padRight("Session", 32) << padRight("Room", 8) << "Invigilator\n"
                 << string(55, '-') << "\n";
            for (int s = 0; s < sys.slotCount(); ++s)
                for (int r = 0; r < sys.roomCount; ++r)
                    if (sys.roomUsed[s][r])
                        cout << padRight(Utils::slotLabel(s), 32) << padRight(sys.rooms[r].id, 8) << sys.duty[s][r] << "\n";
        }
        else
        {
            int s = pickSlot(sys), n = 0;
            if (s >= 0)
            {
                for (int r = 0; r < sys.roomCount; ++r)
                    if (sys.roomUsed[s][r])
                    {
                        cout << "  wrote " << FileManager::exportRoomChart(sys, s, r) << "\n";
                        ++n;
                    }
                if (n == 0)
                    cout << "Nothing to export - generate seating first.\n";
            }
        }
        pressEnter();
    }
}

// ADMIN: undo, reports, benchmark
static void adminUndo(ExamSystem &sys)
{
    while (true)
    {
        banner("UNDO & ACTIVITY LOG");
        cout << "Undo history available: " << sys.undoStack.size() << " action(s)\n1. Undo last action (ArrayStack)\n2. Recent activity (LinkedStack)\n0. Back\n";
        int ch = askInt("Choice: ", 0, 2);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            string msg;
            sys.undoLast(msg);
            FileManager::saveAll(sys);
            cout << msg << "\n";
        }
        else
        {
            int shown = 0;
            sys.activityLog.forEach([&](const string &l)
                                    { if (shown++ < 12) cout << "  " << l << "\n"; });
            if (shown == 0)
                cout << "  (no activity yet)\n";
        }
        pressEnter();
    }
}

static void adminReports(ExamSystem &sys)
{
    banner("EXAM REPORT");
    if (sys.slotCount() == 0)
    {
        cout << "No schedule yet.\n";
        return;
    }
    for (int s = 0; s < sys.slotCount(); ++s)
    {
        int students = 0, cap = 0, rooms = 0, present = 0, seated = sys.seatedCount(s);
        cout << "\n"
             << Utils::slotLabel(s) << "\n  Courses :";
        for (int c = 0; c < sys.courseCount; ++c)
            if (sys.courses[c].slot == s)
            {
                cout << " " << sys.courses[c].code;
                students += sys.courses[c].roster.size();
            }
        for (int r = 0; r < sys.roomCount; ++r)
            if (sys.roomUsed[s][r])
            {
                cap += sys.rooms[r].capacity();
                ++rooms;
            }
        for (SNode<SeatAssignment *> *p = sys.assignments.first(); p; p = p->next)
            if (p->data->slot == s && p->data->present)
                ++present;
        cout << "\n  Students: " << students << "   seated: " << seated << "   waiting: " << sys.waiting[s].size()
             << "\n  Rooms used: " << rooms << "   seat utilisation: " << (cap ? seated * 100 / cap : 0) << "% of " << cap << " seats"
             << "\n  Same-course neighbours: " << sys.countConflicts(s) << "   attendance marked: " << present << "/" << seated << "\n";
    }
}

static long long timeIt(void (*fn)(int *, int), int *base, int n)
{
    int *copy = new int[n];
    for (int i = 0; i < n; ++i)
        copy[i] = base[i];
    auto t0 = chrono::steady_clock::now();
    fn(copy, n);
    auto t1 = chrono::steady_clock::now();
    delete[] copy;
    return chrono::duration_cast<chrono::microseconds>(t1 - t0).count();
}
static bool lessInt(int a, int b) { return a < b; }
static void runBubble(int *a, int n) { Algo::bubbleSort(a, n, lessInt); }
static void runInsertion(int *a, int n) { Algo::insertionSort(a, n, lessInt); }
static void runMerge(int *a, int n) { Algo::mergeSort(a, n, lessInt); }

static void adminBenchmark()
{
    banner("ALGORITHM BENCHMARK (time complexity in practice)");
    cout << padRight("n", 8) << padRight("Bubble (us)", 14) << padRight("Insertion (us)", 16) << "Merge (us)\n"
         << string(50, '-') << "\n";
    srand(42);
    int sizes[4] = {500, 1000, 2000, 4000};
    for (int k = 0; k < 4; ++k)
    {
        int n = sizes[k];
        int *base = new int[n];
        for (int i = 0; i < n; ++i)
            base[i] = rand();
        cout << padRight(to_string(n), 8) << padRight(to_string(timeIt(runBubble, base, n)), 14)
             << padRight(to_string(timeIt(runInsertion, base, n)), 16) << timeIt(runMerge, base, n) << "\n";
        delete[] base;
    }
    cout << "\nDoubling n roughly x4 for the O(n^2) sorts but only a little more than x2 for merge sort O(n log n).\n";
    // search benchmark
    const int N = 20000;
    int *sorted = new int[N];
    for (int i = 0; i < N; ++i)
        sorted[i] = i * 2;
    long long sink = 0;
    auto t0 = chrono::steady_clock::now();
    for (int q = 0; q < 2000; ++q)
        sink += Algo::linearSearch(sorted, N, q * 19 % (N * 2), [](int x)
                                   { return x; });
    auto t1 = chrono::steady_clock::now();
    for (int q = 0; q < 2000; ++q)
        sink += Algo::binarySearchRec(sorted, 0, N - 1, q * 19 % (N * 2), [](int x)
                                      { return x; });
    auto t2 = chrono::steady_clock::now();
    cout << "\n2000 look-ups in " << N << " sorted numbers:\n  linear search O(n)     : " << chrono::duration_cast<chrono::microseconds>(t1 - t0).count()
         << " us\n  binary search O(log n) : " << chrono::duration_cast<chrono::microseconds>(t2 - t1).count() << " us   (check " << (sink > 0) << ")\n";
    delete[] sorted;
}

static void adminMenu(ExamSystem &sys, User *u)
{
    while (true)
    {
        banner("ADMIN DASHBOARD - " + u->ref);
        cout << "1. Students\n2. Courses\n3. Rooms\n4. Exam scheduling\n5. Seating plans\n6. Undo / activity log\n7. Reports\n8. Algorithm benchmark\n0. Logout\n";
        int ch = askInt("Choice: ", 0, 8);
        if (ch == 0)
            return;
        switch (ch)
        {
        case 1:
            adminStudents(sys);
            break;
        case 2:
            adminCourses(sys);
            break;
        case 3:
            adminRooms(sys);
            break;
        case 4:
            adminScheduling(sys);
            break;
        case 5:
            adminSeating(sys);
            break;
        case 6:
            adminUndo(sys);
            break;
        case 7:
            adminReports(sys);
            pressEnter();
            break;
        case 8:
            adminBenchmark();
            pressEnter();
            break;
        }
    }
}

// INVIGILATOR
struct Duty
{
    int slot;
    int room;
};

static int collectDuties(ExamSystem &sys, const string &who, Duty out[])
{
    int n = 0;
    for (int s = 0; s < MAX_SLOTS; ++s)
        for (int r = 0; r < sys.roomCount; ++r)
            if (sys.roomUsed[s][r] && sys.duty[s][r] == who)
            {
                out[n].slot = s;
                out[n].room = r;
                ++n;
            }
    return n;
}
static int pickDuty(ExamSystem &sys, Duty d[], int n)
{
    for (int i = 0; i < n; ++i)
        cout << "  " << i + 1 << ". " << Utils::slotLabel(d[i].slot) << " - Room " << sys.rooms[d[i].room].id << "\n";
    return askInt("Select duty: ", 1, n) - 1;
}

static void checkInDesk(ExamSystem &sys, const Duty &d)
{
    ArrayQueue<string, 100> line; // students waiting at the door (circular array queue)
    while (true)
    {
        banner("CHECK-IN DESK - Room " + sys.rooms[d.room].id + " | " + Utils::slotLabel(d.slot));
        cout << "Students in line: " << line.size() << "\n1. A student arrives (join the line)\n2. Verify next student in line\n0. Back\n";
        int ch = askInt("Choice: ", 0, 2);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            if (line.enqueue(Utils::upper(ask("Roll no: "))))
                cout << "Added to the line.\n";
            else
                cout << "Line is full!\n";
        }
        else
        {
            string roll;
            if (!line.dequeue(roll))
            {
                cout << "Nobody is waiting.\n";
                continue;
            }
            Student *s = sys.findStudent(roll);
            SeatAssignment *sa = s ? sys.findSeatInSlot(s, d.slot) : nullptr;
            if (!s)
                cout << roll << ": NOT FOUND in the system.\n";
            else if (!sa)
                cout << s->name << ": has no exam in this session.\n";
            else if (sa->roomIdx != d.room)
                cout << s->name << ": WRONG ROOM - send to " << sys.rooms[sa->roomIdx].id << ", row " << sa->row + 1 << ", seat " << sa->col + 1 << ".\n";
            else if (sa->present)
                cout << s->name << ": already checked in.\n";
            else
            {
                sa->present = true;
                FileManager::saveAll(sys);
                cout << s->name << ": OK -> row " << sa->row + 1 << ", seat " << sa->col + 1 << " (" << sys.courses[sa->courseIdx].code << "). Marked present.\n";
            }
        }
    }
}

static void invigilatorMenu(ExamSystem &sys, User *u)
{
    while (true)
    {
        banner("INVIGILATOR PANEL - " + u->ref);
        cout << "1. My duty roster\n2. Browse my room charts (next / previous)\n3. Check-in desk (queue)\n4. Attendance summary\n0. Logout\n";
        int ch = askInt("Choice: ", 0, 4);
        if (ch == 0)
            return;
        Duty d[MAX_SLOTS * MAX_ROOMS];
        int n = collectDuties(sys, u->username, d);
        if (n == 0)
        {
            cout << "You have no duties assigned yet. Ask the admin to generate seating.\n";
            pressEnter();
            continue;
        }
        if (ch == 1)
        {
            for (int i = 0; i < n; ++i)
                cout << "  " << Utils::slotLabel(d[i].slot) << " - Room " << sys.rooms[d[i].room].id << " (" << sys.rooms[d[i].room].block << ")\n";
        }
        else if (ch == 2)
        {
            DoublyLinkedList<int> list;
            for (int i = 0; i < n; ++i)
                list.pushBack(i);
            while (true)
            {
                const Duty &cur = d[list.current()];
                cout << "\n"
                     << sys.renderRoomChart(cur.slot, cur.room) << "\nDuty " << list.position() + 1 << " of " << list.size() << "\n";
                string c = Utils::upper(ask("[N]ext  [P]revious  [Q]uit: "));
                if (c == "N")
                {
                    if (!list.moveNext())
                        cout << "Last duty.\n";
                }
                else if (c == "P")
                {
                    if (!list.movePrev())
                        cout << "First duty.\n";
                }
                else if (c == "Q")
                    break;
            }
        }
        else if (ch == 3)
        {
            checkInDesk(sys, d[pickDuty(sys, d, n)]);
        }
        else
        {
            for (int i = 0; i < n; ++i)
            {
                int seated = 0, present = 0;
                for (SNode<SeatAssignment *> *p = sys.assignments.first(); p; p = p->next)
                    if (p->data->slot == d[i].slot && p->data->roomIdx == d[i].room)
                    {
                        ++seated;
                        if (p->data->present)
                            ++present;
                    }
                cout << Utils::slotLabel(d[i].slot) << ", Room " << sys.rooms[d[i].room].id << ": " << present << "/" << seated << " present\n";
                for (SNode<SeatAssignment *> *p = sys.assignments.first(); p; p = p->next)
                    if (p->data->slot == d[i].slot && p->data->roomIdx == d[i].room && !p->data->present)
                        cout << "    absent: " << p->data->student->roll << "  " << p->data->student->name << "\n";
            }
        }
        pressEnter();
    }
}

// STUDENT
static void studentMenu(ExamSystem &sys, User *u)
{
    Student *s = sys.findStudent(u->ref);
    while (true)
    {
        banner("STUDENT PORTAL - " + (s ? s->name : u->username));
        cout << "1. My exam schedule and seats\n2. Change password\n0. Logout\n";
        int ch = askInt("Choice: ", 0, 2);
        if (ch == 0)
            return;
        if (ch == 1)
        {
            if (!s)
            {
                cout << "Student record not found.\n";
            }
            else
            {
                int idx[MAX_ENROLL];
                for (int i = 0; i < s->courseCount; ++i)
                    idx[i] = s->courseIdx[i];
                Algo::insertionSort(idx, s->courseCount, [&](int a, int b) { // earliest exam first, unscheduled last
                    int sa = sys.courses[a].slot < 0 ? 999 : sys.courses[a].slot, sb = sys.courses[b].slot < 0 ? 999 : sys.courses[b].slot;
                    return sa < sb;
                });
                for (int i = 0; i < s->courseCount; ++i)
                {
                    const Course &c = sys.courses[idx[i]];
                    cout << "\n"
                         << c.code << " - " << c.title << "\n  ";
                    if (c.slot < 0)
                    {
                        cout << "Exam date not announced yet.\n";
                        continue;
                    }
                    cout << Utils::slotLabel(c.slot) << "\n  ";
                    SeatAssignment *sa = sys.findSeat(s->roll, idx[i]);
                    if (sa)
                        cout << "Room " << sys.rooms[sa->roomIdx].id << " (Block " << sys.rooms[sa->roomIdx].block << "), Row " << sa->row + 1 << ", Seat " << sa->col + 1 << "\n";
                    else
                        cout << "Seat not published yet.\n";
                }
            }
        }
        else
        {
            string oldPw = ask("Current password: ");
            if (!sys.authenticate(u->username, oldPw))
                cout << "Wrong password.\n";
            else
            {
                string np = ask("New password (min 6 chars): ");
                if (np.size() < 6)
                    cout << "Too short.\n";
                else
                {
                    u->passHash = Utils::hashPassword(np);
                    FileManager::saveAll(sys);
                    cout << "Password changed.\n";
                }
            }
        }
        pressEnter();
    }
}

// LOGIN
void runApp(ExamSystem &sys)
{
    while (true)
    {
        banner("EXAMINATION SEATING ARRANGEMENT SYSTEM - GIKI");
        cout << "1. Login\n0. Exit\n";
        if (askInt("Choice: ", 0, 1) == 0)
        {
            cout << "Saving data... goodbye.\n";
            return;
        }
        User *user = nullptr;
        for (int attempt = 1; attempt <= 3 && !user; ++attempt)
        {
            string name = ask("Username: "), pw = ask("Password: ");
            user = sys.authenticate(name, pw);
            if (!user)
                cout << "Invalid credentials (" << attempt << "/3).\n";
        }
        if (!user)
        {
            cout << "Too many failed attempts.\n";
            continue;
        }
        sys.logActivity("Login: " + user->username + " (" + user->role + ")");
        if (user->role == "ADMIN")
            adminMenu(sys, user);
        else if (user->role == "INVIGILATOR")
            invigilatorMenu(sys, user);
        else
            studentMenu(sys, user);
        FileManager::saveAll(sys);
    }
}
