#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include "System.h"
#include "FileHandler.h"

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

std::string waitingOrder(const System& sys) {
    LinkedList<int> order;
    sys.getWaitingOrder(order);
    return listToString(order);
}

const std::string TMP_FILE = "tmp_main_file.txt";

void writeFile(const std::string& path, const std::string& text) {
    std::ofstream file(path.c_str(), std::ios::binary);
    file << text;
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

bool ambulancesAllFree(const System& sys) {
    return sys.findAmbulance(1)->isFree && sys.findAmbulance(12)->isFree && sys.findAmbulance(3)->isFree;
}

int totalFreeBeds(const System& sys) {
    return sys.findHospital(1)->availableBeds + sys.findHospital(12)->availableBeds
           + sys.findHospital(3)->availableBeds;
}

// A case that is still exactly as it was when it was added
bool isStillWaiting(const System& sys, int id) {
    const Emergency* e = sys.findEmergency(id);
    return e != nullptr && e->status == WAITING && e->ambulanceId == NO_ID
        && e->hospitalId == NO_ID && e->history.size() == 1;
}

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

// Shortest route from node 2 to node 0 in the test map
std::string routeFromNode2To0(const System& sys, int& distance) {
    ShortestPaths paths;
    sys.getGraph().findShortestPaths(2, paths);
    distance = paths.getDistance(0);
    LinkedList<int> path;
    paths.getPath(0, path);
    return listToString(path);
}

// ---------- The 14 edge cases ----------

void test1EmptyHeap() {
    std::cout << "--- 1. Dispatch with an empty heap ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "no waiting") && ambulancesAllFree(sys)
          && totalFreeBeds(sys) == 9, "empty heap: dispatch refused, nothing changed");
}

void test2NoFreeAmbulance() {
    std::cout << "--- 2. No free ambulance ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    for (int id = 1; id <= 4; id++) {
        addCase(sys, id, 2, 3);
    }
    DispatchInfo info;
    std::string message;
    bool first = sys.dispatchNext(info, message);
    bool second = sys.dispatchNext(info, message);
    bool third = sys.dispatchNext(info, message);
    check(first && second && third && sys.getWaitingCount() == 1 && !sys.findAmbulance(1)->isFree
          && !sys.findAmbulance(12)->isFree && !sys.findAmbulance(3)->isFree,
          "three cases dispatched, all three ambulances are busy");
    bool fourth = sys.dispatchNext(info, message);
    check(!fourth && contains(message, "No ambulance is free") && isStillWaiting(sys, 4)
          && sys.getWaitingCount() == 1 && totalFreeBeds(sys) == 12,
          "fourth case refused: still in the heap, no bed reserved");
}

void test3NoFreeBed() {
    std::cout << "--- 3. No hospital with a free bed ---" << std::endl;
    System sys;
    setupSystem(sys, 0, 0, 0);
    addCase(sys, 1, 2, 3);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "No hospital has a free bed"),
          "dispatch refused with the right message");
    check(isStillWaiting(sys, 1) && ambulancesAllFree(sys) && totalFreeBeds(sys) == 0
          && sys.getWaitingCount() == 1, "case stays waiting, ambulances stay free");
}

void test4AmbulanceUnreachable() {
    std::cout << "--- 4. Ambulance unreachable (disconnected node) ---" << std::endl;
    System sys;
    sys.getGraph().reset(4);
    sys.getGraph().addRoad(0, 1, 5);
    sys.addAmbulance(1, 2);
    sys.addHospital(1, 1, 5, 5);
    addCase(sys, 1, 0, 3);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "No free ambulance can reach")
          && isStillWaiting(sys, 1) && sys.findAmbulance(1)->isFree
          && sys.findHospital(1)->availableBeds == 5,
          "refused: free ambulances exist but none can reach the patient, nothing changed");
}

void test5HospitalUnreachable() {
    std::cout << "--- 5. Hospital unreachable (disconnected node) ---" << std::endl;
    System sys;
    sys.getGraph().reset(4);
    sys.getGraph().addRoad(0, 1, 5);
    sys.addAmbulance(1, 1);
    sys.addHospital(1, 2, 5, 5);
    addCase(sys, 1, 0, 3);
    DispatchInfo info;
    std::string message;
    check(!sys.dispatchNext(info, message) && contains(message, "No hospital with a free bed can be reached")
          && isStillWaiting(sys, 1) && sys.findAmbulance(1)->isFree
          && sys.findHospital(1)->availableBeds == 5,
          "refused: hospitals have beds but none can be reached, nothing changed");
}

void test6EqualDistances() {
    std::cout << "--- 6. Equal distances ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 1, 2, 3);
    DispatchInfo info;
    std::string message;
    // Ambulances 1 and 12 are both 7 away, hospitals 1 and 12 are both 6 away
    check(sys.dispatchNext(info, message) && info.ambulanceId == 1 && info.ambulanceDistance == 7
          && info.hospitalId == 1 && info.hospitalDistance == 6,
          "ties are broken by the smaller ID (ambulance 1 over 12, hospital 1 over 12)");
}

void test7EqualSeverities() {
    std::cout << "--- 7. Equal severities: earlier arrival first ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 30, 2, 3);
    addCase(sys, 20, 2, 3);
    addCase(sys, 10, 2, 3);
    check(waitingOrder(sys) == "30 20 10", "order follows arrival, not ID: 30 20 10");
    DispatchInfo info;
    std::string message;
    check(sys.dispatchNext(info, message) && info.caseId == 30 && waitingOrder(sys) == "20 10",
          "the earliest case (30) is dispatched first");
}

void testRecommendedDispatch() {
    std::cout << "--- 7a. Recommended routes follow priority without dispatching ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 30, 2, 2);

    DispatchInfo recommended;
    std::string message;
    bool firstRecommendation = sys.getRecommendedDispatch(recommended, message);
    bool unchanged = sys.getWaitingCount() == 1 && sys.findEmergency(30)->status == WAITING
                     && ambulancesAllFree(sys) && totalFreeBeds(sys) == 15;
    check(firstRecommendation && recommended.caseId == 30 && unchanged,
          "recommended route does not reserve an ambulance or hospital bed");

    addCase(sys, 20, 4, 5);
    bool priorityUpdated = sys.getRecommendedDispatch(recommended, message)
                           && recommended.caseId == 20 && recommended.ambulanceId == 12
                           && recommended.hospitalId == 12
                           && listToString(recommended.routeToPatient) == "4"
                           && listToString(recommended.routeToHospital) == "4 5";
    check(priorityUpdated && sys.findEmergency(20)->status == WAITING
          && sys.findEmergency(30)->status == WAITING && ambulancesAllFree(sys),
          "higher-priority case receives the updated Dijkstra route without changing state");
}

void test8DuplicateId() {
    std::cout << "--- 8. Duplicate case ID ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    std::string first;
    std::string second;
    bool added = sys.addEmergency(7, "Ali", "Cardiac", 2, 3, first);
    bool duplicate = sys.addEmergency(7, "Other", "Fire", 1, 5, second);
    check(added && !duplicate && contains(second, "already exists")
          && sys.findEmergency(7)->patientName == "Ali" && sys.getWaitingCount() == 1,
          "duplicate rejected, the original case is unchanged");
}

void test9InvalidInput() {
    std::cout << "--- 9. Invalid severity and invalid node ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    std::string m1;
    std::string m2;
    std::string m3;
    std::string m4;
    bool low = sys.addEmergency(1, "A", "B", 2, 0, m1);
    bool high = sys.addEmergency(1, "A", "B", 2, 6, m2);
    check(!low && !high && contains(m1, "between 1 and 5") && contains(m2, "between 1 and 5"),
          "severity 0 and 6 are rejected");
    bool tooBig = sys.addEmergency(1, "A", "B", 8, 3, m3);
    bool negative = sys.addEmergency(1, "A", "B", -1, 3, m4);
    check(!tooBig && !negative && contains(m3, "node") && contains(m4, "node"),
          "node 8 and node -1 are rejected (the map has nodes 0 to 7)");
    check(sys.getWaitingCount() == 0 && sys.getActiveCount() == 0 && sys.findEmergency(1) == nullptr,
          "none of the rejected cases was stored");
}

void test10BadFiles() {
    std::cout << "--- 10. Missing or malformed input files ---" << std::endl;
    std::string message;

    System* missing = loadSystem("no_such_folder", message);
    check(missing == nullptr && contains(message, "Cannot open file"), "missing data folder is reported");
    delete missing;

    writeFile(TMP_FILE, "3\n0 A 1 1\n");
    System shortMap;
    check(!loadCityMap(shortMap, TMP_FILE, message) && contains(message, "ended too early")
          && shortMap.getGraph().getNodeCount() == 0, "city map that ends too early is rejected");

    writeFile(TMP_FILE, "3\n0 A 1 x\n");
    System badNumber;
    check(!loadCityMap(badNumber, TMP_FILE, message) && contains(message, "a node line must be")
          && badNumber.getGraph().getNodeCount() == 0, "city map with a letter instead of a number is rejected");

    System noAmbulances;
    noAmbulances.getGraph().reset(4);
    writeFile(TMP_FILE, "1\n1 99 1\n");
    check(!loadAmbulances(noAmbulances, TMP_FILE, message) && contains(message, "not a node"),
          "ambulance at a node that does not exist is rejected");

    System world;
    setupSystem(world, 5, 5, 5);
    writeFile(TMP_FILE, "5 5\n1\n1 Ali Cardiac 2 9 Waiting -1 -1 1 1 Waiting 1\n");
    check(!loadCases(world, TMP_FILE, message) && contains(message, "between 1 and 5")
          && world.getActiveCount() == 0, "cases file with severity 9 is rejected");
}

void test11DischargeNeverDispatched() {
    std::cout << "--- 11. Discharging a case that was never dispatched ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 5, 2, 3);
    std::string m1;
    std::string m2;
    bool discharged = sys.dischargePatient(5, m1);
    bool delivered = sys.markDelivered(5, m2);
    check(!discharged && !delivered && contains(m1, "Waiting") && contains(m2, "Waiting")
          && isStillWaiting(sys, 5) && totalFreeBeds(sys) == 15 && ambulancesAllFree(sys)
          && sys.getDischargedCount() == 0, "a Waiting case cannot be discharged or delivered, nothing changed");

    std::string m3;
    check(!sys.dischargePatient(77, m3) && contains(m3, "not found"), "a case that does not exist is rejected");

    DispatchInfo info;
    std::string m4;
    std::string m5;
    sys.dispatchNext(info, m4);
    check(!sys.dischargePatient(5, m5) && contains(m5, "Dispatched") && sys.findEmergency(5)->status == DISPATCHED,
          "a Dispatched case cannot be discharged before it is delivered");
}

void test12EditKeepsHeapOrder() {
    std::cout << "--- 12. Editing a case keeps the heap ordered ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 1, 2, 2);
    addCase(sys, 2, 2, 4);
    addCase(sys, 3, 2, 3);
    std::string message;
    check(waitingOrder(sys) == "2 3 1", "before editing: severity 4, 3, 2 gives 2 3 1");
    check(sys.editWaitingCase(1, "Patient", "Accident", 2, 5, message) && waitingOrder(sys) == "1 2 3",
          "raising case 1 to severity 5 moves it to the top");
    check(sys.editWaitingCase(2, "Patient", "Accident", 2, 1, message) && waitingOrder(sys) == "1 3 2",
          "lowering case 2 to severity 1 moves it to the bottom");
    DispatchInfo info;
    check(sys.dispatchNext(info, message) && info.caseId == 1 && waitingOrder(sys) == "3 2",
          "the edited case 1 is dispatched first, and the rest stay in order");
}

void test13CancelWaitingCase() {
    std::cout << "--- 13. Cancelling a waiting case ---" << std::endl;
    System sys;
    setupSystem(sys, 5, 5, 5);
    addCase(sys, 1, 2, 2);
    addCase(sys, 2, 2, 4);
    addCase(sys, 3, 2, 3);
    std::string message;
    check(sys.cancelWaitingCase(2, message) && waitingOrder(sys) == "3 1" && sys.findEmergency(2) == nullptr
          && sys.getWaitingCount() == 2 && sys.getActiveCount() == 2,
          "cancelling the top case leaves 3 1 in order, and the case is gone");
    check(!sys.cancelWaitingCase(2, message) && contains(message, "not found"),
          "cancelling it again is rejected");
    DispatchInfo info;
    sys.dispatchNext(info, message);
    check(info.caseId == 3 && !sys.cancelWaitingCase(3, message) && contains(message, "Dispatched")
          && sys.findEmergency(3)->status == DISPATCHED, "a Dispatched case can no longer be cancelled");
}

void test15FullWorkflow() {
    std::cout << "--- 15. Complete workflow: add, dispatch, deliver, discharge ---" << std::endl;
    System sys;
    setupSystem(sys, 1, 3, 5);
    std::string message;
    DispatchInfo info;
    addCase(sys, 201, 2, 3);

    bool dispatched = sys.dispatchNext(info, message);
    check(dispatched && info.ambulanceId == 1 && info.hospitalId == 1
          && sys.findEmergency(201)->status == DISPATCHED && sys.findHospital(1)->availableBeds == 0
          && !sys.findAmbulance(1)->isFree, "dispatch: ambulance 1 busy, hospital 1 bed reserved");

    bool delivered = sys.markDelivered(201, message);
    long long deliveredAt = sys.findEmergency(201)->deliveredAt;
    bool ambulanceMoved = sys.findAmbulance(1)->isFree && sys.findAmbulance(1)->location == 1;
    bool bedStillReserved = sys.findHospital(1)->availableBeds == 0;
    System restored;
    setupSystem(restored, 0, 3, 5);
    bool saved = saveCases(sys, TMP_FILE, message);
    bool loaded = saved && loadCases(restored, TMP_FILE, message);
    check(deliveredAt > 0 && loaded && restored.findEmergency(201) != nullptr
          && restored.findEmergency(201)->deliveredAt == deliveredAt,
          "hospital arrival timestamp is recorded and survives saving and loading");
    bool discharged = sys.dischargePatient(201, message);
    LinkedList<int> history;
    sys.getDischargedIds(history);
    check(delivered && ambulanceMoved && bedStillReserved && discharged
          && sys.findHospital(1)->availableBeds == 1 && sys.getActiveCount() == 0
          && listToString(history) == "201",
          "deliver frees the ambulance at the hospital, discharge frees the bed and fills the history");

    const Emergency* finished = sys.findEmergency(201);
    check(finished != nullptr && historyToString(*finished) == "Waiting Dispatched Delivered Discharged"
          && !sys.addEmergency(201, "A", "B", 1, 3, message) && contains(message, "already exists"),
          "full status history is kept, and the discharged ID cannot be reused");
}

int main() {
    test1EmptyHeap();
    test2NoFreeAmbulance();
    test3NoFreeBed();
    test4AmbulanceUnreachable();
    test5HospitalUnreachable();
    test6EqualDistances();
    test7EqualSeverities();
    testRecommendedDispatch();
    test8DuplicateId();
    test9InvalidInput();
    test10BadFiles();
    test11DischargeNeverDispatched();
    test12EditKeepsHeapOrder();
    test13CancelWaitingCase();
    test15FullWorkflow();

    std::remove(TMP_FILE.c_str());

    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}