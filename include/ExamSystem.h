#pragma once
// ExamSystem = the "model" of the whole application. It owns every data structure and
// implements the business logic. Menus.cpp is the UI and FileManager.cpp is persistence.
#include <string>
#include "Models.h"
#include "HashMap.h"
#include "ExamBST.h"
#include "ConflictGraph.h"
#include "DataStructures.h"

class ExamSystem {
public:
    // ---- arrays: primary storage ----
    Student* students[MAX_STUDENTS];  int studentCount;
    Course   courses[MAX_COURSES];    int courseCount;
    Room     rooms[MAX_ROOMS];        int roomCount;

    // ---- hash maps: O(1) look-ups ----
    HashMap<Student*>        studentIndex;   // roll            -> Student
    HashMap<User*>           userIndex;      // username        -> User
    HashMap<SeatAssignment*> seatIndex;      // "roll|CourseCode" -> seat

    // ---- lists / tree / queues / stacks ----
    SinglyLinkedList<SeatAssignment*> assignments;     // every seat that was handed out
    ExamBST                           timetable;       // chronological exam schedule
    CircularLinkedList<std::string>   invigilators;     // round-robin duty rotation
    LinkedQueue<Unseated>             waiting[MAX_SLOTS];  // overflow students per slot
    ArrayStack<Action, 50>            undoStack;       // admin undo history
    LinkedStack<std::string>          activityLog;     // newest activity on top

    std::string duty[MAX_SLOTS][MAX_ROOMS];            // invigilator for (slot, room)
    bool        roomUsed[MAX_SLOTS][MAX_ROOMS];

    ExamSystem();
    ~ExamSystem();

    // ---- look-ups ----
    int      findCourse(const std::string& code) const;
    Student* findStudent(const std::string& roll) const;
    SeatAssignment* findSeat(const std::string& roll, int courseIdx) const;
    SeatAssignment* findSeatInSlot(Student* s, int slot) const;
    int      slotCount() const;

    // ---- students / courses / rooms ----
    bool addStudent(const std::string& roll, const std::string& name, const std::string& dept,
                    const std::string codes[], int nCodes, bool recordUndo, std::string& err);
    bool addStudentFromLine(const std::string& line, bool recordUndo, std::string& err);
    bool deleteStudent(const std::string& roll, bool recordUndo);
    std::string serializeStudent(const Student& s) const;
    int  addCourse(const std::string& code, const std::string& title);
    bool enrollStudent(Student* s, int courseIdx, std::string& err);
    bool addRoom(const std::string& id, int rows, int cols, const std::string& block);
    void roomOrderByCapacity(int order[]) const;

    // ---- users ----
    void setUserHash(const std::string& user, unsigned int hash, const std::string& role, const std::string& ref);
    void addUser(const std::string& user, const std::string& pw, const std::string& role, const std::string& ref);
    User* authenticate(const std::string& user, const std::string& pw) const;
    void rebuildInvigilators();

    // ---- exam scheduling ----
    void buildConflictGraph(ConflictGraph& g) const;
    int  buildSchedule(std::string& msg);
    void rebuildTimetable();
    bool cancelExam(int courseIdx);

    // ---- seating ----
    int  generateSeating(int slot, bool recordUndo);   // returns students seated, -1 if no exam
    void clearSeating(int slot);
    void assignInvigilators(int slot);
    void fillGrid(int slot, int roomIdx, SeatGrid& grid) const;
    std::string renderRoomChart(int slot, int roomIdx) const;
    int  countConflicts(int slot) const;
    int  seatedCount(int slot) const;

    // ---- undo + log ----
    bool undoLast(std::string& msg);
    void logActivity(const std::string& msg);

private:
    void dropSeat(SeatAssignment* sa);
};
