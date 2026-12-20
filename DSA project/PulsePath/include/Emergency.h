// Emergency case model: statuses, priority-queue WaitingEntry, and status history.
#ifndef EMERGENCY_H
#define EMERGENCY_H

#include <string>
using namespace std;

#include "LinkedList.h"

// Used when a case has no ambulance or hospital assigned yet
const int NO_ID = -1;

enum CaseStatus {
    WAITING,
    DISPATCHED,
    DELIVERED,
    DISCHARGED
};

inline string statusToString(CaseStatus status) {
    switch (status) {
        case WAITING:    return "Waiting";
        case DISPATCHED: return "Dispatched";
        case DELIVERED:  return "Delivered";
        case DISCHARGED: return "Discharged";
    }
    return "Unknown";
}

// One line of a case's status history
struct StatusEntry {
    CaseStatus status;
    int eventNumber;    // 1, 2, 3, ... counts every status change in the system

    StatusEntry(CaseStatus newStatus, int number) : status(newStatus), eventNumber(number) {}
};

// What the heap stores for each waiting case
struct WaitingEntry {
    int caseId;
    int severity;
    int sequence;

    WaitingEntry() : caseId(0), severity(0), sequence(0) {}
    WaitingEntry(int id, int sev, int seq) : caseId(id), severity(sev), sequence(seq) {}

    // Higher severity first. Equal severity: earlier arrival first.
    bool hasHigherPriority(const WaitingEntry& other) const {
        if (severity != other.severity) {
            return severity > other.severity;
        }
        return sequence < other.sequence;
    }
};

struct Emergency {
    int id;
    string patientName;
    string emergencyType;
    int location;
    int severity;
    CaseStatus status;
    int ambulanceId;
    int hospitalId;
    int sequence;
    long long deliveredAt;
    LinkedList<StatusEntry> history;

    Emergency()
        : id(0), patientName(""), emergencyType(""), location(0), severity(1),
          status(WAITING), ambulanceId(NO_ID), hospitalId(NO_ID), sequence(0), deliveredAt(0) {}

    Emergency(int caseId, const string& name, const string& type,
              int node, int sev, int sequenceNumber)
        : id(caseId), patientName(name), emergencyType(type), location(node), severity(sev),
          status(WAITING), ambulanceId(NO_ID), hospitalId(NO_ID), sequence(sequenceNumber), deliveredAt(0) {}

    // Sets the new status and adds it to the end of the history (O(1))
    void changeStatus(CaseStatus newStatus, int eventNumber) {
        status = newStatus;
        history.insertAtTail(StatusEntry(newStatus, eventNumber));
    }
};

#endif