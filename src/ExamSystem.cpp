#include "ExamSystem.h"
#include "Algorithms.h"
#include "Utils.h"
#include <fstream>
#include <sstream>
#include <ctime>
#include <cstdlib>
using namespace std;

ExamSystem::ExamSystem() : studentCount(0), courseCount(0), roomCount(0)
{
    for (int i = 0; i < MAX_STUDENTS; ++i)
        students[i] = nullptr;
    for (int s = 0; s < MAX_SLOTS; ++s)
        for (int r = 0; r < MAX_ROOMS; ++r)
            roomUsed[s][r] = false;
}

ExamSystem::~ExamSystem()
{
    for (int i = 0; i < studentCount; ++i)
        delete students[i];
    for (SNode<SeatAssignment *> *p = assignments.first(); p; p = p->next)
        delete p->data;
    userIndex.forEach([](const string &, User *u)
                      { delete u; });
}

// look-ups
int ExamSystem::findCourse(const string &code) const
{ // O(C)
    string c = Utils::upper(code);
    for (int i = 0; i < courseCount; ++i)
        if (courses[i].code == c)
            return i;
    return -1;
}
Student *ExamSystem::findStudent(const string &roll) const
{ // O(1) average
    Student **p = studentIndex.find(Utils::upper(roll));
    return p ? *p : nullptr;
}
SeatAssignment *ExamSystem::findSeat(const string &roll, int courseIdx) const
{ // O(1) average
    SeatAssignment **p = seatIndex.find(Utils::upper(roll) + "|" + courses[courseIdx].code);
    return p ? *p : nullptr;
}
SeatAssignment *ExamSystem::findSeatInSlot(Student *s, int slot) const
{
    for (int i = 0; i < s->courseCount; ++i)
        if (courses[s->courseIdx[i]].slot == slot)
            return findSeat(s->roll, s->courseIdx[i]);
    return nullptr;
}
int ExamSystem::slotCount() const
{
    int mx = -1;
    for (int c = 0; c < courseCount; ++c)
        if (courses[c].slot > mx)
            mx = courses[c].slot;
    return mx + 1;
}

// students
bool ExamSystem::addStudent(const string &rollIn, const string &name, const string &dept,
                            const string codes[], int nCodes, bool recordUndo, string &err)
{
    string roll = Utils::upper(rollIn);
    if (roll.empty() || name.empty())
    {
        err = "Roll number and name are required.";
        return false;
    }
    if (studentCount >= MAX_STUDENTS)
    {
        err = "Student capacity reached.";
        return false;
    }
    if (findStudent(roll))
    {
        err = "Roll number " + roll + " already exists.";
        return false;
    }
    if (nCodes > MAX_ENROLL)
    {
        err = "A student can take at most " + to_string(MAX_ENROLL) + " courses.";
        return false;
    }
    int idx[MAX_ENROLL];
    for (int i = 0; i < nCodes; ++i)
    {
        idx[i] = findCourse(codes[i]);
        if (idx[i] < 0)
        {
            err = "Unknown course code '" + codes[i] + "'.";
            return false;
        }
        for (int j = 0; j < i; ++j)
            if (idx[j] == idx[i])
            {
                err = "Duplicate course '" + codes[i] + "'.";
                return false;
            }
    }
    Student *s = new Student();
    s->roll = roll;
    s->name = name;
    s->dept = dept;
    s->courseCount = nCodes;
    for (int i = 0; i < nCodes; ++i)
    {
        s->courseIdx[i] = idx[i];
        courses[idx[i]].roster.pushBack(s);
    }
    students[studentCount++] = s;
    studentIndex.put(roll, s);
    if (!userIndex.find(roll))
        addUser(roll, "student123", "STUDENT", roll);
    if (recordUndo)
    {
        Action a;
        a.type = ACT_ADD_STUDENT;
        a.data = roll;
        undoStack.pushDropOldest(a);
        logActivity("Added student " + roll + " (" + name + ")");
    }
    return true;
}

string ExamSystem::serializeStudent(const Student &s) const
{
    string line = s.roll + "," + s.name + "," + s.dept + ",";
    for (int i = 0; i < s.courseCount; ++i)
        line += (i ? ";" : "") + courses[s.courseIdx[i]].code;
    return line;
}

bool ExamSystem::addStudentFromLine(const string &line, bool recordUndo, string &err)
{
    string parts[4];
    int n = Utils::split(line, ',', parts, 4);
    if (n < 3)
    {
        err = "Malformed student record.";
        return false;
    }
    string codes[MAX_ENROLL + 1];
    int nCodes = 0;
    if (n >= 4 && !parts[3].empty())
        nCodes = Utils::split(parts[3], ';', codes, MAX_ENROLL + 1);
    return addStudent(parts[0], parts[1], parts[2], codes, nCodes, recordUndo, err);
}

void ExamSystem::dropSeat(SeatAssignment *sa)
{
    seatIndex.remove(sa->student->roll + "|" + courses[sa->courseIdx].code);
    delete sa;
}

bool ExamSystem::deleteStudent(const string &rollIn, bool recordUndo)
{ // O(S + A)
    Student *s = findStudent(rollIn);
    if (!s)
        return false;
    string snapshot = serializeStudent(*s);
    for (int i = 0; i < s->courseCount; ++i)
        courses[s->courseIdx[i]].roster.remove(s);
    assignments.removeIf([&](SeatAssignment *sa)
                         { if (sa->student != s) return false; dropSeat(sa); return true; });
    for (int sl = 0; sl < MAX_SLOTS; ++sl)
        waiting[sl].removeIf([&](const Unseated &u)
                             { return u.student == s; });
    for (int i = 0; i < studentCount; ++i)
        if (students[i] == s)
        {
            for (int j = i; j < studentCount - 1; ++j)
                students[j] = students[j + 1];
            break;
        }
    students[--studentCount] = nullptr;
    studentIndex.remove(s->roll);
    User **u = userIndex.find(s->roll);
    if (u)
    {
        delete *u;
        userIndex.remove(s->roll);
    }
    string roll = s->roll;
    delete s;
    if (recordUndo)
    {
        Action a;
        a.type = ACT_DELETE_STUDENT;
        a.data = snapshot;
        undoStack.pushDropOldest(a);
        logActivity("Deleted student " + roll);
    }
    return true;
}

// courses / rooms
int ExamSystem::addCourse(const string &codeIn, const string &title)
{
    string code = Utils::upper(codeIn);
    if (code.empty() || courseCount >= MAX_COURSES || findCourse(code) >= 0)
        return -1;
    courses[courseCount].code = code;
    courses[courseCount].title = title;
    return courseCount++;
}

bool ExamSystem::enrollStudent(Student *s, int c, string &err)
{
    if (c < 0)
    {
        err = "Unknown course.";
        return false;
    }
    for (int i = 0; i < s->courseCount; ++i)
        if (s->courseIdx[i] == c)
        {
            err = "Already enrolled.";
            return false;
        }
    if (s->courseCount >= MAX_ENROLL)
    {
        err = "Student already has the maximum number of courses.";
        return false;
    }
    s->courseIdx[s->courseCount++] = c;
    courses[c].roster.pushBack(s);
    logActivity("Enrolled " + s->roll + " in " + courses[c].code);
    return true;
}

bool ExamSystem::addRoom(const string &idIn, int rows, int cols, const string &block)
{
    string id = Utils::upper(idIn);
    if (id.empty() || roomCount >= MAX_ROOMS || rows < 1 || cols < 1 || rows > MAX_ROWS || cols > MAX_COLS)
        return false;
    for (int i = 0; i < roomCount; ++i)
        if (rooms[i].id == id)
            return false;
    rooms[roomCount].id = id;
    rooms[roomCount].rows = rows;
    rooms[roomCount].cols = cols;
    rooms[roomCount].block = block;
    ++roomCount;
    return true;
}

// Rooms sorted by capacity (largest first) using insertion sort (R is tiny).  O(R^2)
void ExamSystem::roomOrderByCapacity(int order[]) const
{
    for (int i = 0; i < roomCount; ++i)
        order[i] = i;
    Algo::insertionSort(order, roomCount, [this](int a, int b)
                        { return rooms[a].capacity() > rooms[b].capacity(); });
}

// users
void ExamSystem::setUserHash(const string &user, unsigned int hash, const string &role, const string &ref)
{
    User **ex = userIndex.find(user);
    if (ex)
    {
        (*ex)->passHash = hash;
        (*ex)->role = role;
        (*ex)->ref = ref;
        return;
    }
    User *u = new User();
    u->username = user;
    u->passHash = hash;
    u->role = role;
    u->ref = ref;
    userIndex.put(user, u);
}
void ExamSystem::addUser(const string &user, const string &pw, const string &role, const string &ref)
{
    setUserHash(user, Utils::hashPassword(pw), role, ref);
}
User *ExamSystem::authenticate(const string &user, const string &pw) const
{
    User **u = userIndex.find(user);
    if (!u || (*u)->passHash != Utils::hashPassword(pw))
        return nullptr;
    return *u;
}
void ExamSystem::rebuildInvigilators()
{
    string names[50];
    int n = 0;
    userIndex.forEach([&](const string &k, User *u)
                      { if (u->role == "INVIGILATOR" && n < 50) names[n++] = k; });
    Algo::mergeSort(names, n, [](const string &a, const string &b)
                    { return a < b; }); // deterministic order
    invigilators.clear();
    for (int i = 0; i < n; ++i)
        invigilators.add(names[i]);
}

// scheduling
void ExamSystem::buildConflictGraph(ConflictGraph &g) const
{ // O(S * k^2 * deg)
    g.init(courseCount);
    for (int i = 0; i < studentCount; ++i)
    {
        const Student *s = students[i];
        for (int a = 0; a < s->courseCount; ++a)
            for (int b = a + 1; b < s->courseCount; ++b)
                g.addEdge(s->courseIdx[a], s->courseIdx[b]);
    }
}

void ExamSystem::rebuildTimetable()
{
    timetable.clear();
    for (int c = 0; c < courseCount; ++c)
        if (courses[c].slot >= 0)
        {
            Exam e;
            e.slot = courses[c].slot;
            e.courseIdx = c;
            timetable.insert(e);
        }
}

int ExamSystem::buildSchedule(string &msg)
{
    if (courseCount == 0)
    {
        msg = "No courses defined.";
        return -1;
    }
    ConflictGraph g;
    buildConflictGraph(g);
    int color[MAX_COURSES];
    int slots = g.colorWelshPowell(color);
    if (slots > MAX_SLOTS)
    {
        msg = "Needs " + to_string(slots) + " slots but only " + to_string(MAX_SLOTS) + " are supported.";
        return -1;
    }
    for (int s = 0; s < MAX_SLOTS; ++s)
        clearSeating(s); // old seating is now invalid
    for (int c = 0; c < courseCount; ++c)
        courses[c].slot = color[c];
    rebuildTimetable();
    msg = "Schedule built: " + to_string(courseCount) + " courses placed into " + to_string(slots) + " slots.";
    logActivity(msg);
    return slots;
}

bool ExamSystem::cancelExam(int c)
{
    if (c < 0 || courses[c].slot < 0)
        return false;
    int slot = courses[c].slot;
    timetable.remove(slot, c);
    assignments.removeIf([&](SeatAssignment *sa)
                         { if (sa->courseIdx != c) return false; dropSeat(sa); return true; });
    for (int sl = 0; sl < MAX_SLOTS; ++sl)
        waiting[sl].removeIf([&](const Unseated &u)
                             { return u.courseIdx == c; });
    courses[c].slot = -1;
    logActivity("Cancelled exam " + courses[c].code);
    return true;
}

// seating
void ExamSystem::clearSeating(int slot)
{
    assignments.removeIf([&](SeatAssignment *sa)
                         { if (sa->slot != slot) return false; dropSeat(sa); return true; });
    waiting[slot].clear();
    for (int r = 0; r < MAX_ROOMS; ++r)
    {
        duty[slot][r].clear();
        roomUsed[slot][r] = false;
    }
}

// ---------------------------------------------------------------------------
// Anti-cheating seat allocation for one slot.
//   1. One queue per course (students sorted by roll number with merge sort).
//   2. Rooms are used largest-first.
//   3. Seats are filled row by row. For every seat we pick the course with the MOST
//      students still waiting that is NOT the course of the left or front neighbour.
//      If no such course exists the seat is left empty (checkerboard effect).
//   4. Students who do not fit in any room go to the waiting queue.
// Time: O(R*seats*C + S log S)    Space: O(S)
// ---------------------------------------------------------------------------
int ExamSystem::generateSeating(int slot, bool recordUndo)
{
    clearSeating(slot);
    LinkedQueue<Student *> q[MAX_COURSES];
    int remaining[MAX_COURSES];
    for (int i = 0; i < MAX_COURSES; ++i)
        remaining[i] = 0;
    int total = 0;
    HashMap<bool> seen; // detects a student with two exams in one slot

    for (int c = 0; c < courseCount; ++c)
    {
        if (courses[c].slot != slot || courses[c].roster.empty())
            continue;
        int n = courses[c].roster.size(), i = 0;
        Student **arr = new Student *[n];
        for (SNode<Student *> *p = courses[c].roster.first(); p; p = p->next)
            arr[i++] = p->data;
        Algo::mergeSort(arr, n, [](Student *a, Student *b)
                        { return a->roll < b->roll; });
        for (i = 0; i < n; ++i)
        {
            if (seen.find(arr[i]->roll))
            {
                Unseated u;
                u.student = arr[i];
                u.courseIdx = c;
                waiting[slot].enqueue(u);
                continue;
            }
            seen.put(arr[i]->roll, true);
            q[c].enqueue(arr[i]);
            ++remaining[c];
            ++total;
        }
        delete[] arr;
    }
    if (total == 0 && waiting[slot].empty())
        return -1;

    int order[MAX_ROOMS];
    roomOrderByCapacity(order);
    int seated = 0;
    for (int k = 0; k < roomCount && total > 0; ++k)
    {
        int ri = order[k];
        int cg[MAX_ROWS][MAX_COLS];
        for (int r = 0; r < MAX_ROWS; ++r)
            for (int c = 0; c < MAX_COLS; ++c)
                cg[r][c] = -1;
        for (int r = 0; r < rooms[ri].rows && total > 0; ++r)
        {
            for (int c = 0; c < rooms[ri].cols && total > 0; ++c)
            {
                int left = c > 0 ? cg[r][c - 1] : -1;
                int up = r > 0 ? cg[r - 1][c] : -1;
                int best = -1;
                for (int x = 0; x < courseCount; ++x)
                    if (remaining[x] > 0 && x != left && x != up && (best == -1 || remaining[x] > remaining[best]))
                        best = x;
                if (best == -1)
                    continue; // leave the seat empty
                Student *s = nullptr;
                q[best].dequeue(s);
                --remaining[best];
                --total;
                ++seated;
                cg[r][c] = best;
                SeatAssignment *sa = new SeatAssignment(slot, ri, r, c, s, best);
                assignments.pushBack(sa);
                seatIndex.put(s->roll + "|" + courses[best].code, sa);
                roomUsed[slot][ri] = true;
            }
        }
    }
    for (int x = 0; x < courseCount; ++x)
    { // overflow -> waiting queue
        Student *s = nullptr;
        while (q[x].dequeue(s))
        {
            Unseated u;
            u.student = s;
            u.courseIdx = x;
            waiting[slot].enqueue(u);
        }
    }
    assignInvigilators(slot);
    if (recordUndo)
    {
        Action a;
        a.type = ACT_GENERATE_SEATING;
        a.data = to_string(slot);
        undoStack.pushDropOldest(a);
        logActivity("Generated seating for " + Utils::slotLabel(slot) + " (" + to_string(seated) + " seated)");
    }
    return seated;
}

// Round-robin duty allocation with the circular linked list.  O(R)
void ExamSystem::assignInvigilators(int slot)
{
    if (invigilators.size() == 0)
        return;
    invigilators.resetTurn();
    for (int r = 0; r < roomCount; ++r)
        if (roomUsed[slot][r])
            duty[slot][r] = invigilators.nextTurn();
}

void ExamSystem::fillGrid(int slot, int roomIdx, SeatGrid &grid) const
{ // O(A)
    for (int r = 0; r < MAX_ROWS; ++r)
        for (int c = 0; c < MAX_COLS; ++c)
            grid[r][c] = nullptr;
    for (SNode<SeatAssignment *> *p = assignments.first(); p; p = p->next)
        if (p->data->slot == slot && p->data->roomIdx == roomIdx)
            grid[p->data->row][p->data->col] = p->data;
}

// Counts neighbouring (left/right/up/down) seats that hold the SAME course. Should be 0.
int ExamSystem::countConflicts(int slot) const
{
    int bad = 0;
    for (int ri = 0; ri < roomCount; ++ri)
    {
        if (!roomUsed[slot][ri])
            continue;
        SeatGrid g;
        fillGrid(slot, ri, g);
        for (int r = 0; r < rooms[ri].rows; ++r)
            for (int c = 0; c < rooms[ri].cols; ++c)
            {
                if (!g[r][c])
                    continue;
                if (c + 1 < rooms[ri].cols && g[r][c + 1] && g[r][c + 1]->courseIdx == g[r][c]->courseIdx)
                    ++bad;
                if (r + 1 < rooms[ri].rows && g[r + 1][c] && g[r + 1][c]->courseIdx == g[r][c]->courseIdx)
                    ++bad;
            }
    }
    return bad;
}

int ExamSystem::seatedCount(int slot) const
{
    int n = 0;
    for (SNode<SeatAssignment *> *p = assignments.first(); p; p = p->next)
        if (p->data->slot == slot)
            ++n;
    return n;
}

string ExamSystem::renderRoomChart(int slot, int ri) const
{
    SeatGrid g;
    fillGrid(slot, ri, g);
    const Room &rm = rooms[ri];
    ostringstream os;
    os << "=== Room " << rm.id << " (Block " << rm.block << ") | " << Utils::slotLabel(slot) << " ===\n";
    os << "Invigilator: " << (duty[slot][ri].empty() ? "(unassigned)" : duty[slot][ri]) << "\n";
    os << "Legend:";
    for (int c = 0; c < courseCount; ++c)
        if (courses[c].slot == slot)
            os << "  " << char('A' + c) << "=" << courses[c].code;
    os << "\n\n            [ INVIGILATOR DESK ]\n\n    ";
    for (int c = 0; c < rm.cols; ++c)
        os << Utils::padRight("C" + to_string(c + 1), 10);
    os << "\n";
    for (int r = 0; r < rm.rows; ++r)
    {
        os << Utils::padRight("R" + to_string(r + 1), 4);
        for (int c = 0; c < rm.cols; ++c)
        {
            if (g[r][c])
                os << Utils::padRight(g[r][c]->student->roll + "/" + char('A' + g[r][c]->courseIdx), 10);
            else
                os << Utils::padRight("--", 10);
        }
        os << "\n";
    }
    return os.str();
}

// undo + log
bool ExamSystem::undoLast(string &msg)
{
    Action a;
    if (!undoStack.pop(a))
    {
        msg = "Nothing to undo.";
        return false;
    }
    string err;
    switch (a.type)
    {
    case ACT_ADD_STUDENT:
        deleteStudent(a.data, false);
        msg = "Undone: student " + a.data + " was removed again.";
        break;
    case ACT_DELETE_STUDENT:
        msg = addStudentFromLine(a.data, false, err) ? "Undone: deleted student restored (seat must be regenerated)."
                                                     : "Undo failed: " + err;
        break;
    case ACT_GENERATE_SEATING:
    {
        int slot = atoi(a.data.c_str());
        clearSeating(slot);
        msg = "Undone: seating for " + Utils::slotLabel(slot) + " was cleared.";
        break;
    }
    }
    logActivity(msg);
    return true;
}

void ExamSystem::logActivity(const string &msg)
{
    time_t t = time(nullptr);
    char hms[16], full[32];
    strftime(hms, sizeof hms, "%H:%M:%S", localtime(&t));
    strftime(full, sizeof full, "%Y-%m-%d %H:%M:%S", localtime(&t));
    activityLog.push(string("[") + hms + "] " + msg);
    ofstream f("logs/activity.log", ios::app);
    if (f)
        f << full << "  " << msg << "\n";
}
