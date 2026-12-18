#pragma once
#include <string>
#include "DataStructures.h"

const int MAX_STUDENTS = 500;
const int MAX_COURSES  = 30;
const int MAX_ROOMS    = 20;
const int MAX_ENROLL   = 6;     // max courses per student
const int MAX_ROWS     = 10;
const int MAX_COLS     = 10;
const int MAX_SLOTS    = 10;    // exam sessions (2 per day -> 5 days)

struct Student {
    std::string roll, name, dept;
    int courseIdx[MAX_ENROLL];                 // array of indices into ExamSystem::courses
    int courseCount;
    Student() : courseCount(0) {}
};

struct Course {
    std::string code, title;
    int slot;                                  // -1 = not scheduled yet
    SinglyLinkedList<Student*> roster;         // dynamic list of enrolled students
    Course() : slot(-1) {}
};

struct Room {
    std::string id, block;
    int rows, cols;
    Room() : rows(0), cols(0) {}
    int capacity() const { return rows * cols; }
};

struct SeatAssignment {
    int slot, roomIdx, row, col;
    Student* student;
    int courseIdx;
    bool present;
    SeatAssignment(int s, int ri, int r, int c, Student* st, int ci)
        : slot(s), roomIdx(ri), row(r), col(c), student(st), courseIdx(ci), present(false) {}
};
typedef SeatAssignment* SeatGrid[MAX_ROWS][MAX_COLS];   // 2-D array used to draw a room

struct User {
    std::string username, role, ref;           // role: ADMIN | INVIGILATOR | STUDENT
    unsigned int passHash;
    User() : passHash(0) {}
};

struct Exam { int slot; int courseIdx; Exam() : slot(0), courseIdx(0) {} };

struct Unseated { Student* student; int courseIdx; Unseated() : student(nullptr), courseIdx(-1) {} };

enum ActionType { ACT_ADD_STUDENT, ACT_DELETE_STUDENT, ACT_GENERATE_SEATING };
struct Action { ActionType type; std::string data; Action() : type(ACT_ADD_STUDENT) {} };
