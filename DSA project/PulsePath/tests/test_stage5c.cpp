#include <iostream>
#include <sstream>
#include <string>
#include "System.h"

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        std::cout << "[PASS] " << name << std::endl;
        passed++;
    } else {
        std::cout << "[FAIL] " << name << std::endl;
        failed++;
    }
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

std::string listToString(const LinkedList<int>& list) {
    std::stringstream out;
    for (ListNode<int>* current = list.getHead(); current != nullptr; current = current->next) {
        if (current != list.getHead()) {
            out << " ";
        }
        out << current->data;
    }
    return out.str();
}

// Test map, 8 nodes. Roads (length):
//   0-3 (5)  3-4 (5)  1-3 (4)  3-5 (4)  2-3 (2)  0-1 (2)  4-5 (3)  5-6 (3)  6-7 (2)
// Ambulances: 1 at node 0, 12 at node 4, 3 at node 7
// Hospitals:  1 at node 1, 12 at node 5, 3 at node 6
void setupSystem(System& sys, int beds1, int beds12, int beds3) {
    Graph& graph = sys.getGraph();
    graph.reset(8);
    graph.addRoad(0, 3, 5);
    graph.addRoad(3, 4, 5);
    graph.addRoad(1, 3, 4);
    graph.addRoad(3, 5, 4);
    graph.addRoad(2, 3, 2);
    graph.addRoad(0, 1, 2);
    graph.addRoad(4, 5, 3);
    graph.addRoad(5, 6, 3);
    graph.addRoad(6, 7, 2);
    sys.addAmbulance(1, 0);
    sys.addAmbulance(12, 4);
    sys.addAmbulance(3, 7);
    sys.addHospital(1, 1, 5, beds1);
    sys.addHospital(12, 5, 5, beds12);
    sys.addHospital(3, 6, 5, beds3);
}

bool addCase(System& sys, int id, int node, int severity) {
    std::string message;
    return sys.addEmergency(id, "Patient", "Accident", node, severity, message);
}

bool resourcesUntouched(const System& sys, int beds1, int beds12, int beds3) {
    return sys.findAmbulance(1)->isFree && sys.findAmbulance(12)->isFree && sys.findAmbulance(3)->isFree
        && sys.findHospital(1)->availableBeds == beds1 && sys.findHospital(12)->availableBeds == beds12
        && sys.findHospital(3)->availableBeds == beds3;
}

bool isStillWaiting(const System& sys, int id) {
    const Emergency* emergency = sys.findEmergency(id);
    return emergency != nullptr && emergency->status == WAITING && emergency->ambulanceId == NO_ID
        && emergency->hospitalId == NO_ID && emergency->history.size() == 1;
}

// "Waiting Dispatched Delivered"
std::string historyToString(const Emergency& emergency) {
    std::stringstream out;
    for (ListNode<StatusEntry>* current = emergency.history.getHead();
         current != nullptr; current = current->next) {
        if (current != emergency.history.getHead()) {
            out << " ";
        }
        out << statusToString(current->data.status);
    }
    return out.str();
}

bool eventNumbersIncrease(const Emergency& emergency) {
    ListNode<StatusEntry>* current = emergency.history.getHead();
    while (current != nullptr && current->next != nullptr) {
        if (current->next->data.eventNumber <= current->data.eventNumber) {
            return false;
        }
        current = current->next;
    }
    return true;
}

// Add, dispatch, deliver and discharge one case. True only if every step worked.
bool runFullCycle(System& sys, int id, int node, int severity) {
    std::string message;
    DispatchInfo info;
    return addCase(sys, id, node, severity) && sys.dispatchNext(info, message) && info.caseId == id
        && sys.markDelivered(id, message) && sys.dischargePatient(id, message);
}

void testLifecycle() {
    std::cout << "--- Full lifecycle ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    DispatchInfo info;
    std::string message;
    addCase(sys, 201, 2, 3);
    sys.dispatchNext(info, message);     // ambulance 1 and hospital 1 (hospital 1 now has 0 beds)

    check(!sys.cancelWaitingCase(201, message) && contains(message, "Dispatched")
          && !sys.editWaitingCase(201, "A", "B", 2, 3, message) && contains(message, "Dispatched"),
          "a Dispatched case can no longer be cancelled or edited");
    check(!sys.dischargePatient(201, message) && contains(message, "Dispatched")
          && sys.findEmergency(201)->status == DISPATCHED && sys.findHospital(1)->availableBeds == 0
          && sys.getActiveCount() == 1 && sys.getDischargedCount() == 0,
          "discharge before delivery is rejected and changes nothing");

    bool ok = sys.markDelivered(201, message);
    const Emergency* delivered = sys.findEmergency(201);
    check(ok && contains(message, "201") && delivered != nullptr && delivered->status == DELIVERED
          && historyToString(*delivered) == "Waiting Dispatched Delivered" && eventNumbersIncrease(*delivered),
          "mark delivered: status Delivered, history Waiting Dispatched Delivered");
    check(sys.findAmbulance(1)->isFree && sys.findAmbulance(1)->location == 1
          && sys.findHospital(1)->availableBeds == 0 && sys.getActiveCount() == 1,
          "ambulance 1 is free at hospital 1's node (1), and the bed stays reserved");
    check(!sys.markDelivered(201, message) && contains(message, "Delivered")
          && sys.findEmergency(201)->history.size() == 3, "marking delivered twice is rejected");

    ok = sys.dischargePatient(201, message);
    const Emergency* discharged = sys.findEmergency(201);
    check(ok && discharged != nullptr && discharged->status == DISCHARGED
          && historyToString(*discharged) == "Waiting Dispatched Delivered Discharged"
          && eventNumbersIncrease(*discharged) && discharged->ambulanceId == 1 && discharged->hospitalId == 1,
          "discharge: status Discharged, full history kept, ambulance and hospital IDs kept");
    check(sys.findHospital(1)->availableBeds == 1 && sys.getActiveCount() == 0
          && sys.getDischargedCount() == 1 && sys.getWaitingCount() == 0,
          "the bed is free again and the case moved from active cases to history");
    check(!sys.dischargePatient(201, message) && contains(message, "already Discharged")
          && !sys.markDelivered(201, message) && contains(message, "already Discharged")
          && sys.findHospital(1)->availableBeds == 1,
          "a discharged case cannot be discharged or delivered again, and the bed is not freed twice");
    check(!sys.addEmergency(201, "A", "B", 1, 3, message) && contains(message, "already exists")
          && !sys.cancelWaitingCase(201, message) && !sys.editWaitingCase(201, "A", "B", 1, 3, message),
          "a discharged ID cannot be reused, cancelled or edited");
}

void testNeverDispatched() {
    std::cout << "--- Case that was never dispatched ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    addCase(sys, 202, 2, 3);
    std::string message;

    check(!sys.markDelivered(202, message) && contains(message, "Waiting")
          && !sys.dischargePatient(202, message) && contains(message, "Waiting"),
          "a Waiting case cannot be marked delivered or discharged");
    check(isStillWaiting(sys, 202) && resourcesUntouched(sys, 1, 3, 5) && sys.getWaitingCount() == 1
          && sys.getDischargedCount() == 0, "the rejected requests changed nothing");
    check(!sys.markDelivered(999, message) && contains(message, "not found")
          && !sys.dischargePatient(999, message) && contains(message, "not found"),
          "a missing case is rejected for both operations");
}

void testAmbulanceLocation() {
    std::cout << "--- Ambulance location after delivery ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    DispatchInfo info;
    std::string message;

    addCase(sys, 301, 2, 3);
    sys.dispatchNext(info, message);
    sys.markDelivered(301, message);         // ambulance 1 is now at node 1, hospital 1 is still full
    addCase(sys, 302, 2, 3);
    bool ok = sys.dispatchNext(info, message);
    check(ok && info.caseId == 302 && info.ambulanceId == 1 && info.ambulanceDistance == 6
          && listToString(info.routeToPatient) == "1 3 2" && info.hospitalId == 12
          && listToString(info.routeToHospital) == "2 3 5",
          "ambulance 1 now starts from node 1 (distance 6, not 7), and full hospital 1 is skipped");

    sys.dischargePatient(301, message);      // hospital 1 gets its bed back
    addCase(sys, 303, 2, 3);
    ok = sys.dispatchNext(info, message);
    check(ok && info.caseId == 303 && info.ambulanceId == 12 && info.hospitalId == 1
          && sys.findHospital(1)->availableBeds == 0,
          "the bed freed by the discharge is used again (hospital 1 ties with 12 and has the smaller ID)");
}

void testHistoryOrder() {
    std::cout << "--- History order ---" << std::endl;
    System sys;
    setupSystem(sys, 2, 2, 2);
    bool allWorked = runFullCycle(sys, 5, 2, 3) && runFullCycle(sys, 3, 2, 3)
                     && runFullCycle(sys, 9, 2, 3) && runFullCycle(sys, 1, 2, 3);
    LinkedList<int> ids;
    sys.getDischargedIds(ids);

    check(allWorked && sys.getDischargedCount() == 4 && sys.getActiveCount() == 0
          && sys.getWaitingCount() == 0, "four cases went through the whole cycle");
    check(listToString(ids) == "1 3 5 9", "history is sorted by ID although cases were discharged as 5 3 9 1");
    check(resourcesUntouched(sys, 2, 2, 2), "all ambulances are free and all beds are back to 2");
    const Emergency* found = sys.findEmergency(3);
    check(found != nullptr && found->status == DISCHARGED && found->patientName == "Patient"
          && sys.findEmergency(4) == nullptr, "history search finds case 3 and does not find case 4");
}

void testSortedIdLists() {
    std::cout << "--- Sorted ID lists ---" << std::endl;
    LinkedList<int> ids;
    ids.insertAtTail(99);
    System empty;
    empty.getActiveCaseIds(ids);
    check(ids.isEmpty() && empty.getAmbulanceCount() == 0 && empty.getHospitalCount() == 0,
          "lists on a new system are empty, and the old list contents are removed");

    System sys;
    setupSystem(sys, 5, 5, 5);
    // IDs 1, 12 and 23 land in the same hash bucket, so hash order is not ID order
    addCase(sys, 23, 2, 3);
    addCase(sys, 1, 2, 3);
    addCase(sys, 12, 2, 3);
    addCase(sys, 5, 2, 3);
    sys.getActiveCaseIds(ids);
    check(listToString(ids) == "1 5 12 23" && sys.getActiveCount() == 4, "active case IDs come out sorted");

    LinkedList<int> hospitalIds;
    sys.getAmbulanceIds(ids);
    sys.getHospitalIds(hospitalIds);
    check(listToString(ids) == "1 3 12" && listToString(hospitalIds) == "1 3 12"
          && sys.getAmbulanceCount() == 3 && sys.getHospitalCount() == 3,
          "ambulance and hospital IDs come out sorted");

    DispatchInfo info;
    std::string message;
    sys.dispatchNext(info, message);                    // case 23 arrived first, so it goes first
    sys.cancelWaitingCase(5, message);
    sys.getActiveCaseIds(ids);
    check(info.caseId == 23 && listToString(ids) == "1 12 23" && sys.getWaitingCount() == 2,
          "a dispatched case stays in the active list, a cancelled case leaves it");
}

int main() {
    testLifecycle();
    testNeverDispatched();
    testAmbulanceLocation();
    testHistoryOrder();
    testSortedIdLists();
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}