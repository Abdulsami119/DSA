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

std::string waitingOrderToString(const System& sys) {
    LinkedList<int> order;
    sys.getWaitingOrder(order);
    return listToString(order);
}

// Test map, 8 nodes. Roads (length):
//   0-3 (5)  3-4 (5)  1-3 (4)  3-5 (4)  2-3 (2)  0-1 (2)  4-5 (3)  5-6 (3)  6-7 (2)
// Ambulances: 1 at node 0, 12 at node 4, 3 at node 7
// Hospitals:  1 at node 1, 12 at node 5, 3 at node 6
// IDs 1 and 12 land in the same hash bucket and 12 is visited first,
// so the "smaller ID wins a tie" rule really has to work.
// Distances from a patient at node 2: node 0 = 7, node 4 = 7, node 7 = 11,
//                                     node 1 = 6, node 5 = 6, node 6 = 9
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

// All ambulances free and the bed counts as given
bool resourcesUntouched(const System& sys, int beds1, int beds12, int beds3) {
    return sys.findAmbulance(1)->isFree && sys.findAmbulance(12)->isFree && sys.findAmbulance(3)->isFree
        && sys.findHospital(1)->availableBeds == beds1 && sys.findHospital(12)->availableBeds == beds12
        && sys.findHospital(3)->availableBeds == beds3;
}

// A case that is still exactly as it was when it was added
bool isStillWaiting(const System& sys, int id) {
    const Emergency* emergency = sys.findEmergency(id);
    return emergency != nullptr && emergency->status == WAITING && emergency->ambulanceId == NO_ID
        && emergency->hospitalId == NO_ID && emergency->history.size() == 1;
}

void testEmptyHeap() {
    std::cout << "--- Empty waiting list ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "no waiting") && info.caseId == NO_ID
          && resourcesUntouched(sys, 1, 3, 5), "dispatch with an empty heap does nothing");
}

void testNormalDispatches() {
    std::cout << "--- Normal dispatches ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    addCase(sys, 201, 2, 3);
    addCase(sys, 202, 2, 3);
    addCase(sys, 203, 2, 3);
    addCase(sys, 204, 2, 3);
    DispatchInfo info;
    std::string message;

    bool ok = sys.dispatchNext(info, message);
    check(ok && contains(message, "201") && info.caseId == 201 && info.ambulanceId == 1
          && info.hospitalId == 1 && info.ambulanceDistance == 7 && info.hospitalDistance == 6,
          "first case 201: tie between ambulances 1 and 12 and between hospitals 1 and 12, smaller ID wins");
    check(listToString(info.routeToPatient) == "0 3 2" && listToString(info.routeToHospital) == "2 3 1",
          "routes are in travel order: ambulance 0 3 2, then hospital 2 3 1");
    const Emergency* first = sys.findEmergency(201);
    check(first != nullptr && first->status == DISPATCHED && first->ambulanceId == 1 && first->hospitalId == 1
          && first->history.size() == 2 && first->history.getHead()->data.status == WAITING
          && first->history.getHead()->next->data.status == DISPATCHED
          && first->history.getHead()->next->data.eventNumber > first->history.getHead()->data.eventNumber,
          "case 201 is Dispatched with IDs stored and history Waiting then Dispatched");
    check(!sys.findAmbulance(1)->isFree && sys.findAmbulance(12)->isFree && sys.findHospital(1)->availableBeds == 0
          && sys.getWaitingCount() == 3 && sys.getActiveCount() == 4,
          "ambulance 1 is busy, hospital 1 lost its bed, case left the heap but stays active");

    ok = sys.dispatchNext(info, message);
    check(ok && info.caseId == 202 && info.ambulanceId == 12 && info.hospitalId == 12
          && info.ambulanceDistance == 7 && info.hospitalDistance == 6,
          "second case 202: busy ambulance 1 and full hospital 1 are skipped");
    check(listToString(info.routeToPatient) == "4 3 2" && listToString(info.routeToHospital) == "2 3 5",
          "second routes are 4 3 2 and 2 3 5");
    check(!sys.findAmbulance(12)->isFree && sys.findHospital(1)->availableBeds == 0
          && sys.findHospital(12)->availableBeds == 2 && sys.getWaitingCount() == 2,
          "ambulance 12 busy, hospital 12 has 2 beds left");

    ok = sys.dispatchNext(info, message);
    check(ok && info.caseId == 203 && info.ambulanceId == 3 && info.hospitalId == 12
          && info.ambulanceDistance == 11 && info.hospitalDistance == 6
          && listToString(info.routeToPatient) == "7 6 5 3 2" && listToString(info.routeToHospital) == "2 3 5",
          "third case 203: only ambulance 3 is left, distance 11, route 7 6 5 3 2");
    check(!sys.findAmbulance(3)->isFree && sys.findHospital(12)->availableBeds == 1 && sys.getWaitingCount() == 1,
          "all three ambulances are busy now");

    ok = sys.dispatchNext(info, message);
    check(!ok && contains(message, "No ambulance is free") && info.caseId == NO_ID,
          "fourth case: no free ambulance, dispatch refused");
    check(isStillWaiting(sys, 204) && sys.getWaitingCount() == 1 && sys.findHospital(12)->availableBeds == 1
          && sys.findHospital(1)->availableBeds == 0 && sys.findHospital(3)->availableBeds == 5
          && waitingOrderToString(sys) == "204", "refused case 204 is still in the heap and nothing changed");
}

void testPriorityOrder() {
    std::cout << "--- Priority order ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 301, 2, 2);
    addCase(sys, 302, 2, 5);
    addCase(sys, 303, 2, 5);

    std::stringstream caseOrder;
    std::stringstream ambulanceOrder;
    for (int i = 0; i < 3; i++) {
        DispatchInfo info;
        std::string message;
        if (sys.dispatchNext(info, message)) {
            if (i > 0) {
                caseOrder << " ";
                ambulanceOrder << " ";
            }
            caseOrder << info.caseId;
            ambulanceOrder << info.ambulanceId;
        }
    }
    check(caseOrder.str() == "302 303 301",
          "dispatch order: severity 5 first, equal severity by arrival (302, 303), then severity 2");
    check(ambulanceOrder.str() == "1 12 3", "each dispatch used the nearest ambulance still free");
    check(sys.getWaitingCount() == 0 && sys.getActiveCount() == 3, "heap is empty, three cases are active");
}

void testAmbulanceAtPatient() {
    std::cout << "--- Ambulance already at the patient ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 401, 0, 3);
    DispatchInfo info;
    std::string message;

    bool ok = sys.dispatchNext(info, message);
    check(ok && info.ambulanceId == 1 && info.ambulanceDistance == 0 && info.hospitalId == 1
          && info.hospitalDistance == 2, "ambulance 1 is at node 0 with the patient: distance 0");
    check(listToString(info.routeToPatient) == "0" && listToString(info.routeToHospital) == "0 1",
          "routes are just node 0, then 0 1");
}

void testNoBeds() {
    std::cout << "--- No free hospital bed ---" << std::endl;
    System sys;
    setupSystem(sys, 0, 0, 0);
    addCase(sys, 501, 2, 3);
    DispatchInfo info;
    std::string message;

    check(!sys.dispatchNext(info, message) && contains(message, "No hospital has a free bed")
          && !contains(message, "ambulance"), "dispatch refused: no hospital has a free bed");
    check(isStillWaiting(sys, 501) && resourcesUntouched(sys, 0, 0, 0) && sys.getWaitingCount() == 1,
          "case stays waiting, ambulances stay free, beds unchanged");
}

void testAmbulancesUnreachable() {
    std::cout << "--- Unreachable ambulances ---" << std::endl;
    System sys;
    sys.getGraph().reset(4);
    sys.getGraph().addRoad(0, 1, 5);
    // Node 2 (ambulance) is disconnected; hospital at node 1 is reachable from patient at node 0
    sys.addAmbulance(1, 2);
    sys.addHospital(1, 1, 5, 5);
    addCase(sys, 601, 0, 3);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "No free ambulance can reach")
          && !contains(message, "hospital"), "dispatch refused: free ambulances exist but none can be reached");
    check(isStillWaiting(sys, 601) && sys.findAmbulance(1)->isFree && sys.findHospital(1)->availableBeds == 5
          && sys.getWaitingCount() == 1, "nothing changed after the refusal");
}

void testHospitalsUnreachable() {
    std::cout << "--- Unreachable hospitals ---" << std::endl;
    System sys;
    sys.getGraph().reset(4);
    sys.getGraph().addRoad(0, 1, 5);
    // Node 2 (hospital) is disconnected; ambulance at node 1 is reachable from patient at node 0
    sys.addAmbulance(1, 1);
    sys.addHospital(1, 2, 5, 5);
    addCase(sys, 701, 0, 3);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message)
          && contains(message, "No hospital with a free bed can be reached") && !contains(message, "ambulance"),
          "dispatch refused: hospitals have beds but none can be reached");
    check(isStillWaiting(sys, 701) && sys.findAmbulance(1)->isFree && sys.findHospital(1)->availableBeds == 5
          && sys.getWaitingCount() == 1, "nothing changed after the refusal");
}

void testBothUnreachable() {
    std::cout << "--- Both unreachable ---" << std::endl;
    System sys;
    sys.getGraph().reset(4);
    sys.getGraph().addRoad(1, 2, 5);
    // Patient at node 0 is isolated
    sys.addAmbulance(1, 1);
    sys.addHospital(1, 2, 5, 5);
    addCase(sys, 801, 0, 3);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "ambulance")
          && contains(message, "hospital"), "patient cut off: both problems are reported");
    check(isStillWaiting(sys, 801) && sys.findAmbulance(1)->isFree && sys.findHospital(1)->availableBeds == 5,
          "nothing changed after the refusal");
}

int main() {
    testEmptyHeap();
    testNormalDispatches();
    testPriorityOrder();
    testAmbulanceAtPatient();
    testNoBeds();
    testAmbulancesUnreachable();
    testHospitalsUnreachable();
    testBothUnreachable();
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}