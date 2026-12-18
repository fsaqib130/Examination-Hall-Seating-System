#include "FileManager.h"
#include "Utils.h"
#include <fstream>
#include <iostream>
#include <cstdlib>
using namespace std;

static bool skipLine(const string &l) { return l.empty() || l[0] == '#'; }

static void loadCourses(ExamSystem &sys)
{ // courses.txt: code,title,slot
    ifstream f("data/courses.txt");
    string line;
    while (getline(f, line))
    {
        line = Utils::trim(line);
        if (skipLine(line))
            continue;
        string p[3];
        int n = Utils::split(line, ',', p, 3);
        if (n < 2)
            continue;
        int idx = sys.addCourse(p[0], p[1]);
        if (idx >= 0 && n == 3)
        {
            int s = atoi(p[2].c_str());
            if (s >= 0 && s < MAX_SLOTS)
                sys.courses[idx].slot = s;
        }
    }
}
static void loadStudents(ExamSystem &sys)
{ // students.txt: roll,name,dept,C1;C2;C3
    ifstream f("data/students.txt");
    string line, err;
    while (getline(f, line))
    {
        line = Utils::trim(line);
        if (skipLine(line))
            continue;
        if (!sys.addStudentFromLine(line, false, err))
            cerr << "[students.txt] skipped: " << err << "\n";
    }
}
static void loadRooms(ExamSystem &sys)
{ // rooms.txt: id,rows,cols,block
    ifstream f("data/rooms.txt");
    string line;
    while (getline(f, line))
    {
        line = Utils::trim(line);
        if (skipLine(line))
            continue;
        string p[4];
        if (Utils::split(line, ',', p, 4) < 4)
            continue;
        sys.addRoom(p[0], atoi(p[1].c_str()), atoi(p[2].c_str()), p[3]);
    }
}
static void saveUsers(ExamSystem &sys)
{ // users.txt: username,hash,role,ref
    ofstream f("data/users.txt");
    sys.userIndex.forEach([&](const string &k, User *u)
                          { f << k << "," << u->passHash << "," << u->role << "," << u->ref << "\n"; });
}
static void loadUsers(ExamSystem &sys)
{
    ifstream f("data/users.txt");
    if (!f)
    { // first run: create default staff accounts
        sys.addUser("admin", "admin123", "ADMIN", "Exam Controller");
        sys.addUser("inv1", "inv123", "INVIGILATOR", "Invigilator 1");
        sys.addUser("inv2", "inv123", "INVIGILATOR", "Invigilator 2");
        sys.addUser("inv3", "inv123", "INVIGILATOR", "Invigilator 3");
        saveUsers(sys);
        return;
    }
    string line;
    while (getline(f, line))
    {
        line = Utils::trim(line);
        if (skipLine(line))
            continue;
        string p[4];
        if (Utils::split(line, ',', p, 4) < 4)
            continue;
        sys.setUserHash(p[0], (unsigned int)strtoul(p[1].c_str(), nullptr, 10), p[2], p[3]);
    }
}
static void loadSeating(ExamSystem &sys)
{
    // S,slot,roomId,row,col,roll,courseCode,present | D,slot,roomId,invigilator | W,slot,roll,courseCode
    ifstream f("data/seating.txt");
    string line;
    while (getline(f, line))
    {
        line = Utils::trim(line);
        if (skipLine(line))
            continue;
        string p[8];
        int n = Utils::split(line, ',', p, 8);
        int slot = n > 1 ? atoi(p[1].c_str()) : -1;
        if (slot < 0 || slot >= MAX_SLOTS)
            continue;
        if (p[0] == "S" && n == 8)
        {
            int ri = -1;
            for (int i = 0; i < sys.roomCount; ++i)
                if (sys.rooms[i].id == p[2])
                    ri = i;
            Student *s = sys.findStudent(p[5]);
            int ci = sys.findCourse(p[6]);
            if (ri < 0 || !s || ci < 0)
                continue;
            SeatAssignment *sa = new SeatAssignment(slot, ri, atoi(p[3].c_str()), atoi(p[4].c_str()), s, ci);
            sa->present = (p[7] == "1");
            sys.assignments.pushBack(sa);
            sys.seatIndex.put(s->roll + "|" + sys.courses[ci].code, sa);
            sys.roomUsed[slot][ri] = true;
        }
        else if (p[0] == "D" && n >= 4)
        {
            for (int i = 0; i < sys.roomCount; ++i)
                if (sys.rooms[i].id == p[2])
                    sys.duty[slot][i] = p[3];
        }
        else if (p[0] == "W" && n >= 4)
        {
            Unseated u;
            u.student = sys.findStudent(p[2]);
            u.courseIdx = sys.findCourse(p[3]);
            if (u.student && u.courseIdx >= 0)
                sys.waiting[slot].enqueue(u);
        }
    }
}

void FileManager::loadAll(ExamSystem &sys)
{
    loadCourses(sys);
    loadStudents(sys);
    loadRooms(sys);
    loadUsers(sys);
    loadSeating(sys);
    sys.rebuildTimetable();
    sys.rebuildInvigilators();
}

void FileManager::saveAll(ExamSystem &sys)
{
    {
        ofstream f("data/courses.txt");
        f << "# code,title,slot(-1 = not scheduled)\n";
        for (int i = 0; i < sys.courseCount; ++i)
            f << sys.courses[i].code << "," << sys.courses[i].title << "," << sys.courses[i].slot << "\n";
    }
    {
        ofstream f("data/students.txt");
        f << "# roll,name,dept,courses separated by ;\n";
        for (int i = 0; i < sys.studentCount; ++i)
            f << sys.serializeStudent(*sys.students[i]) << "\n";
    }
    {
        ofstream f("data/rooms.txt");
        f << "# id,rows,cols,block\n";
        for (int i = 0; i < sys.roomCount; ++i)
            f << sys.rooms[i].id << "," << sys.rooms[i].rows << "," << sys.rooms[i].cols << "," << sys.rooms[i].block << "\n";
    }
    saveUsers(sys);
    {
        ofstream f("data/seating.txt");
        for (SNode<SeatAssignment *> *p = sys.assignments.first(); p; p = p->next)
        {
            const SeatAssignment *a = p->data;
            f << "S," << a->slot << "," << sys.rooms[a->roomIdx].id << "," << a->row << "," << a->col << ","
              << a->student->roll << "," << sys.courses[a->courseIdx].code << "," << (a->present ? 1 : 0) << "\n";
        }
        for (int s = 0; s < MAX_SLOTS; ++s)
        {
            for (int r = 0; r < sys.roomCount; ++r)
                if (sys.roomUsed[s][r] && !sys.duty[s][r].empty())
                    f << "D," << s << "," << sys.rooms[r].id << "," << sys.duty[s][r] << "\n";
            sys.waiting[s].forEach([&](const Unseated &u)
                                   { f << "W," << s << "," << u.student->roll << "," << sys.courses[u.courseIdx].code << "\n"; });
        }
    }
}

string FileManager::exportRoomChart(const ExamSystem &sys, int slot, int roomIdx)
{
    string path = "output/slot" + to_string(slot + 1) + "_" + sys.rooms[roomIdx].id + ".txt";
    ofstream f(path);
    f << sys.renderRoomChart(slot, roomIdx);
    return path;
}
