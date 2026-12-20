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

const std::string TMP_CASES = "tmp_stage6b_cases.txt";
const std::string TMP_MAP2 = "tmp_stage6b_map2.txt";
const std::string TMP_AMB2 = "tmp_stage6b_ambulances2.txt";
const std::string TMP_HOS2 = "tmp_stage6b_hospitals2.txt";
const std::string TMP_CASES2 = "tmp_stage6b_cases2.txt";

void writeFile(const std::string& path, const std::string& text) {
    std::ofstream file(path.c_str(), std::ios::binary);
    file << text;
}

// Reads a whole file. Carriage returns are removed so the text is the same on every system.
std::string readFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string raw = buffer.str();
    std::string text;
    for (size_t i = 0; i < raw.size(); i++) {
        if (raw[i] != '\r') {
            text += raw[i];
        }
    }
    return text;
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

// "4 5 6"
std::string eventsToString(const Emergency& emergency) {
    std::stringstream out;
    for (ListNode<StatusEntry>* current = emergency.history.getHead();
         current != nullptr; current = current->next) {
        if (current != emergency.history.getHead()) {
            out << " ";
        }
        out << current->data.eventNumber;
    }
    return out.str();
}

bool sameMap(const Graph& a, const Graph& b) {
    if (a.getNodeCount() != b.getNodeCount() || a.countRoads() != b.countRoads()) {
        return false;
    }
    int n = a.getNodeCount();
    for (int i = 0; i < n; i++) {
        if (a.getNodeInfo(i).name != b.getNodeInfo(i).name || a.getNodeInfo(i).x != b.getNodeInfo(i).x
            || a.getNodeInfo(i).y != b.getNodeInfo(i).y) {
            return false;
        }
        for (int j = 0; j < n; j++) {
            if (a.roadExists(i, j) != b.roadExists(i, j)) {
                return false;
            }
            if (a.roadExists(i, j) && a.getRoadLength(i, j) != b.getRoadLength(i, j)) {
                return false;
            }
        }
    }
    return true;
}

bool sameCase(const Emergency& a, const Emergency& b) {
    if (a.id != b.id || a.patientName != b.patientName || a.emergencyType != b.emergencyType
        || a.location != b.location || a.severity != b.severity || a.status != b.status
        || a.ambulanceId != b.ambulanceId || a.hospitalId != b.hospitalId || a.sequence != b.sequence
        || a.history.size() != b.history.size()) {
        return false;
    }
    ListNode<StatusEntry>* x = a.history.getHead();
    ListNode<StatusEntry>* y = b.history.getHead();
    while (x != nullptr && y != nullptr) {
        if (x->data.status != y->data.status || x->data.eventNumber != y->data.eventNumber) {
            return false;
        }
        x = x->next;
        y = y->next;
    }
    return true;
}

// Compares everything the files are supposed to keep
bool sameSystem(const System& a, const System& b) {
    if (a.getNextSequence() != b.getNextSequence() || a.getEventCounter() != b.getEventCounter()) {
        return false;
    }
    if (!sameMap(a.getGraph(), b.getGraph())) {
        return false;
    }

    LinkedList<int> idsA;
    LinkedList<int> idsB;
    a.getActiveCaseIds(idsA);
    b.getActiveCaseIds(idsB);
    if (listToString(idsA) != listToString(idsB)) {
        return false;
    }
    for (ListNode<int>* current = idsA.getHead(); current != nullptr; current = current->next) {
        if (!sameCase(*a.findEmergency(current->data), *b.findEmergency(current->data))) {
            return false;
        }
    }

    a.getDischargedIds(idsA);
    b.getDischargedIds(idsB);
    if (listToString(idsA) != listToString(idsB)) {
        return false;
    }
    for (ListNode<int>* current = idsA.getHead(); current != nullptr; current = current->next) {
        if (!sameCase(*a.findEmergency(current->data), *b.findEmergency(current->data))) {
            return false;
        }
    }

    a.getWaitingOrder(idsA);
    b.getWaitingOrder(idsB);
    if (listToString(idsA) != listToString(idsB)) {
        return false;
    }

    a.getAmbulanceIds(idsA);
    b.getAmbulanceIds(idsB);
    if (listToString(idsA) != listToString(idsB)) {
        return false;
    }
    for (ListNode<int>* current = idsA.getHead(); current != nullptr; current = current->next) {
        const Ambulance* x = a.findAmbulance(current->data);
        const Ambulance* y = b.findAmbulance(current->data);
        if (x->location != y->location || x->isFree != y->isFree) {
            return false;
        }
    }

    a.getHospitalIds(idsA);
    b.getHospitalIds(idsB);
    if (listToString(idsA) != listToString(idsB)) {
        return false;
    }
    for (ListNode<int>* current = idsA.getHead(); current != nullptr; current = current->next) {
        const Hospital* x = a.findHospital(current->data);
        const Hospital* y = b.findHospital(current->data);
        if (x->location != y->location || x->totalBeds != y->totalBeds
            || x->availableBeds != y->availableBeds) {
            return false;
        }
    }
    return true;
}

// Small test world: 4 nodes in a line (0-1-2-3), every road 5 long
// Ambulances: 1 at node 0, 2 at node 3.  Hospitals: 1 at node 1, 2 at node 2 (5 beds each)
void setupWorld(System& sys, bool ambulance1Free = true, int beds1 = 5, int beds2 = 5) {
    Graph& graph = sys.getGraph();
    graph.reset(4);
    graph.addRoad(0, 1, 5);
    graph.addRoad(1, 2, 5);
    graph.addRoad(2, 3, 5);
    sys.addAmbulance(1, 0, ambulance1Free);
    sys.addAmbulance(2, 3, true);
    sys.addHospital(1, 1, 5, beds1);
    sys.addHospital(2, 2, 5, beds2);
}

const std::string HEADER = "10 20\n";
const std::string WAITING_1 = "1 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting 1\n";

// A cases file with the usual header and exactly one case line
std::string oneCase(const std::string& line) {
    return HEADER + "1\n" + line + "\n";
}

// True if loading the text as a cases file fails with expectedPart in the message
bool casesFail(const std::string& content, const std::string& expectedPart,
               bool ambulance1Free = true, int beds1 = 5, int beds2 = 5) {
    System sys;
    setupWorld(sys, ambulance1Free, beds1, beds2);
    writeFile(TMP_CASES, content);
    std::string message;
    bool loaded = loadCases(sys, TMP_CASES, message);
    return !loaded && contains(message, expectedPart);
}

void testSampleFolder() {
    std::cout << "--- Sample data folder ---" << std::endl;
    std::string message;
    System* sys = loadSystem("data", message);
    check(sys != nullptr && contains(message, "4 cases") && sys->getWaitingCount() == 3
          && sys->getActiveCount() == 3 && sys->getDischargedCount() == 1 && sys->getAmbulanceCount() == 3
          && sys->getHospitalCount() == 3, "loadSystem(data) loads the map, ambulances, hospitals and 4 cases");
    if (sys == nullptr) {
        return;
    }

    LinkedList<int> order;
    LinkedList<int> discharged;
    sys->getWaitingOrder(order);
    sys->getDischargedIds(discharged);
    const Emergency* old = sys->findEmergency(100);
    check(listToString(order) == "101 102 103" && listToString(discharged) == "100" && old != nullptr
          && old->status == DISCHARGED && old->patientName == "Imran" && old->ambulanceId == 1
          && old->hospitalId == 1 && historyToString(*old) == "Waiting Dispatched Delivered Discharged",
          "waiting order is 101 102 103, and case 100 is in the history with its full status log");

    check(!sys->addEmergency(100, "A", "B", 1, 3, message) && contains(message, "already exists")
          && sys->addEmergency(104, "Zain", "Fall", 0, 1, message) && sys->findEmergency(104)->sequence == 5
          && sys->findEmergency(104)->history.getHead()->data.eventNumber == 8,
          "the loaded counters continue: ID 100 is taken, new case gets arrival number 5 and event 8");

    DispatchInfo info;
    bool dispatched = sys->dispatchNext(info, message);
    sys->getWaitingOrder(order);
    check(dispatched && info.caseId == 101 && info.ambulanceId == 2 && info.ambulanceDistance == 6
          && info.hospitalId == 1 && info.hospitalDistance == 6 && listToString(order) == "102 103 104",
          "a loaded waiting case dispatches correctly: case 101 gets ambulance 2 and hospital 1");
    delete sys;
}

void testValidCases() {
    std::cout << "--- Valid cases file ---" << std::endl;
    // World: ambulance 1 is busy, hospitals 1 and 2 each have 1 occupied bed
    std::string content =
        "# test cases\n"
        "10 20\n"
        "4\n"
        "1 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting 1\n"
        "2 Sara Accident 3 5 Dispatched 1 1 2 2 Waiting 2 Dispatched 3\n"
        "3 Omar Stroke 1 4 Delivered 2 2 3 3 Waiting 4 Dispatched 5 Delivered 6\n"
        "4 Hina Fever 0 1 Discharged 2 1 4 4 Waiting 7 Dispatched 8 Delivered 9 Discharged 10\n";
    System sys;
    setupWorld(sys, false, 4, 4);
    writeFile(TMP_CASES, content);
    std::string message;
    bool loaded = loadCases(sys, TMP_CASES, message);

    check(loaded && contains(message, "4 cases") && sys.getWaitingCount() == 1 && sys.getActiveCount() == 3
          && sys.getDischargedCount() == 1, "4 cases loaded: 1 waiting, 3 active, 1 discharged");

    const Emergency* delivered = sys.findEmergency(3);
    check(delivered != nullptr && delivered->patientName == "Omar" && delivered->emergencyType == "Stroke"
          && delivered->location == 1 && delivered->severity == 4 && delivered->status == DELIVERED
          && delivered->ambulanceId == 2 && delivered->hospitalId == 2 && delivered->sequence == 3
          && historyToString(*delivered) == "Waiting Dispatched Delivered"
          && eventsToString(*delivered) == "4 5 6", "case 3 has all its fields and its status history");

    LinkedList<int> activeIds;
    sys.getActiveCaseIds(activeIds);
    const Emergency* old = sys.findEmergency(4);
    check(old != nullptr && old->status == DISCHARGED && eventsToString(*old) == "7 8 9 10"
          && historyToString(*old) == "Waiting Dispatched Delivered Discharged"
          && listToString(activeIds) == "1 2 3", "case 4 went into the history, not the active cases");

    bool added = sys.addEmergency(5, "New", "Fall", 0, 2, message);
    check(loaded && sys.getNextSequence() == 11 && sys.getEventCounter() == 21 && added
          && sys.findEmergency(5)->sequence == 10 && sys.findEmergency(5)->history.getHead()->data.eventNumber == 21,
          "saved counters are restored: the next case gets arrival number 10 and event 21");

    DispatchInfo info;
    bool dispatched = sys.dispatchNext(info, message);
    check(dispatched && info.caseId == 1 && info.ambulanceId == 2 && info.ambulanceDistance == 5
          && info.hospitalId == 2 && info.hospitalDistance == 0,
          "the loaded waiting case 1 is in the heap and is dispatched first (severity 3 beats 2)");
}

void testFormatTolerance() {
    std::cout << "--- Formatting tolerance ---" << std::endl;
    std::string text =
        "\xEF\xBB\xBF# cases file\r\n"
        "\r\n"
        "10 20\r\n"
        "1\r\n"
        "   # one case follows\r\n"
        "1\tAli\tCardiac 2   3 Waiting -1 -1 1 1 Waiting 1  \r\n"
        "\r\n";
    writeFile(TMP_CASES, text);
    System sys;
    setupWorld(sys);
    std::string message;
    bool loaded = loadCases(sys, TMP_CASES, message);
    check(loaded && sys.getActiveCount() == 1 && sys.findEmergency(1)->patientName == "Ali"
          && sys.findEmergency(1)->location == 2 && sys.findEmergency(1)->severity == 3,
          "Windows line endings, byte order mark, comments, tabs and extra spaces are accepted");
}

void testMalformedCases() {
    std::cout << "--- Malformed cases files ---" << std::endl;
    std::string message;

    System withWorld;
    setupWorld(withWorld);
    check(!loadCases(withWorld, "no_such_file_cases.txt", message) && contains(message, "Cannot open file"),
          "missing file is reported");

    System noMap;
    writeFile(TMP_CASES, HEADER + "0\n");
    check(!loadCases(noMap, TMP_CASES, message) && contains(message, "city map"),
          "cases cannot be loaded before the city map");

    System busy;
    setupWorld(busy);
    busy.addEmergency(7, "Early", "Fall", 1, 2, message);
    writeFile(TMP_CASES, HEADER + "1\n" + WAITING_1);
    check(!loadCases(busy, TMP_CASES, message) && contains(message, "no cases yet") && busy.getActiveCount() == 1,
          "cases cannot be loaded into a system that already has cases");

    check(casesFail("", "ended too early"), "empty file");
    check(casesFail("abc def\n0\n", "two whole numbers") && casesFail("5\n0\n", "two whole numbers"),
          "first line is not two whole numbers");
    check(casesFail("0 5\n0\n", "at least 1") && casesFail("5 -1\n0\n", "cannot be negative"),
          "next arrival number 0 and negative event counter");
    check(casesFail("10 20\n", "ended too early") && casesFail(HEADER + "2\n" + WAITING_1, "ended too early"),
          "case count line missing, and fewer case lines than the count");
    check(casesFail(HEADER + "200000\n", "between 0 and 100000"), "case count too large");
    check(casesFail(HEADER + "1\n" + WAITING_1 + "2 X Y 1 1 Waiting -1 -1 2 1 Waiting 2\n", "extra data"),
          "extra line after the last case");
    check(casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 1"), "a case line must be")
          && casesFail(oneCase("1 Ali Cardiac x 3 Waiting -1 -1 1 1 Waiting 1"), "a case line must be")
          && casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting"), "a case line must be"),
          "too few fields, a letter instead of a number, and a missing event number");
    check(casesFail(oneCase("1 Ali Cardiac 2 3 Sleeping -1 -1 1 1 Waiting 1"), "status must be"),
          "unknown status word");
    check(casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 1 2 Waiting 1 Dispatched 2"), "history length of 1"),
          "history length that does not match the status");
    check(casesFail(oneCase("0 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting 1"), "positive")
          && casesFail(oneCase("-4 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting 1"), "positive"),
          "case ID 0 and a negative case ID");
    check(casesFail(HEADER + "2\n" + WAITING_1 + "1 Sara Accident 3 5 Waiting -1 -1 2 1 Waiting 2\n", "listed twice"),
          "duplicate case ID");
    check(casesFail(oneCase("1 Ali Cardiac 9 3 Waiting -1 -1 1 1 Waiting 1"), "not a node"),
          "patient at a node that does not exist");
    check(casesFail(oneCase("1 Ali Cardiac 2 6 Waiting -1 -1 1 1 Waiting 1"), "between 1 and 5")
          && casesFail(oneCase("1 Ali Cardiac 2 6 Waiting -1 -1 1 1 Waiting 1"), "line 3")
          && casesFail(oneCase("1 Ali Cardiac 2 0 Waiting -1 -1 1 1 Waiting 1"), "between 1 and 5"),
          "severity 6 and 0, and the message gives the line number");
    check(casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 0 1 Waiting 1"), "arrival number must be")
          && casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 10 1 Waiting 1"), "arrival number must be"),
          "arrival number 0, and an arrival number not below the next one");
    check(casesFail(HEADER + "2\n" + WAITING_1 + "2 Sara Accident 3 5 Waiting -1 -1 1 1 Waiting 2\n",
                    "arrival number 1 is already used"), "two cases with the same arrival number");
    check(casesFail(oneCase("1 Ali Cardiac 2 3 Waiting 1 -1 1 1 Waiting 1"), "cannot have an ambulance or hospital")
          && casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 1 1 1 Waiting 1"), "cannot have an ambulance or hospital"),
          "a Waiting case with an ambulance or a hospital");
    check(casesFail(oneCase("2 Sara Accident 3 5 Dispatched 9 1 2 2 Waiting 2 Dispatched 3"), "ambulance 9 does not exist")
          && casesFail(oneCase("2 Sara Accident 3 5 Dispatched 1 9 2 2 Waiting 2 Dispatched 3"), "hospital 9 does not exist"),
          "a Dispatched case with an unknown ambulance or hospital");
    check(casesFail(oneCase("2 Sara Accident 3 5 Dispatched 1 1 2 2 Dispatched 2 Waiting 3"),
                    "history entry 1 should be Waiting"), "history entries in the wrong order");
    check(casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting 0"), "event numbers must be")
          && casesFail(oneCase("1 Ali Cardiac 2 3 Waiting -1 -1 1 1 Waiting 21"), "event numbers must be"),
          "event number 0 and an event number above the counter");
    check(casesFail(oneCase("2 Sara Accident 3 5 Dispatched 1 1 2 2 Waiting 5 Dispatched 5"), "keep increasing")
          && casesFail(oneCase("2 Sara Accident 3 5 Dispatched 1 1 2 2 Waiting 6 Dispatched 5"), "keep increasing"),
          "event numbers inside a case that do not increase");
    check(casesFail(HEADER + "2\n" + WAITING_1 + "3 Omar Stroke 1 4 Waiting -1 -1 2 1 Waiting 1\n",
                    "event number 1 is already used"), "two cases using the same event number");
}

void testResourceChecks() {
    std::cout << "--- Cases against ambulances and beds ---" << std::endl;
    std::string dispatched2 = "2 Sara Accident 3 5 Dispatched 1 1 2 2 Waiting 2 Dispatched 3\n";

    check(casesFail(HEADER + "1\n" + dispatched2, "marked free but a Dispatched case uses it"),
          "ambulance marked free, but a Dispatched case uses it");
    check(casesFail("1 0\n0\n", "marked busy but no Dispatched case", false, 5, 5),
          "ambulance marked busy, but no Dispatched case uses it");
    check(casesFail(HEADER + "2\n" + dispatched2 + "5 Hina Fever 0 2 Dispatched 1 1 5 2 Waiting 5 Dispatched 6\n",
                    "assigned to 2 Dispatched cases", false, 3, 5),
          "two Dispatched cases using the same ambulance");
    check(casesFail(oneCase("3 Omar Stroke 1 4 Delivered 2 2 3 3 Waiting 4 Dispatched 5 Delivered 6"),
                    "hospital 2 has too few occupied beds"),
          "a Delivered case in a hospital that shows no occupied bed");

    System sys;
    setupWorld(sys, true, 2, 2);
    writeFile(TMP_CASES, "1 0\n0\n");
    std::string message;
    check(loadCases(sys, TMP_CASES, message) && contains(message, "0 cases") && sys.getActiveCount() == 0,
          "occupied beds with no cases are allowed (patients who were already in the hospital)");
}

void testSaveAndReload() {
    std::cout << "--- Saving and reloading the whole system ---" << std::endl;
    std::string message;
    System* original = loadSystem("data", message);
    if (original == nullptr) {
        check(false, "the sample data loads (needed for this test)");
        return;
    }

    // Bring the system into a mixed state: Discharged, Delivered, Dispatched, Waiting, one cancelled case
    DispatchInfo info;
    original->dispatchNext(info, message);                        // 101: ambulance 2, hospital 1
    original->markDelivered(101, message);
    original->addEmergency(104, "Zain", "Fall", 8, 4, message);
    original->dispatchNext(info, message);                        // 104: ambulance 3, hospital 2
    original->addEmergency(105, "Maria", "Burn", 17, 1, message);
    original->cancelWaitingCase(105, message);                    // leaves a gap in the numbers

    bool saved = saveSystem(*original, "tests", message) && contains(message, "Saved");
    check(saved, "the whole system is saved into four files");

    System* reloaded = loadSystem("tests", message);
    check(reloaded != nullptr && sameSystem(*original, *reloaded),
          "the reloaded system equals the original (cases, history, resources, counters)");
    if (reloaded == nullptr) {
        delete original;
        return;
    }

    saveCityMap(*reloaded, TMP_MAP2, message);
    saveAmbulances(*reloaded, TMP_AMB2, message);
    saveHospitals(*reloaded, TMP_HOS2, message);
    saveCases(*reloaded, TMP_CASES2, message);
    check(readFile("tests/city_map.txt") == readFile(TMP_MAP2) && readFile("tests/ambulances.txt") == readFile(TMP_AMB2)
          && readFile("tests/hospitals.txt") == readFile(TMP_HOS2) && readFile("tests/cases.txt") == readFile(TMP_CASES2),
          "saving the reloaded system gives exactly the same four files");

    std::string casesText = readFile("tests/cases.txt");
    const std::string deliveredPrefix =
        "101 Ahmed Heart_attack 3 5 Delivered 2 1 2 3 Waiting 5 Dispatched 8 Delivered 9 ";
    size_t headerEnd = casesText.find('\n');
    size_t countEnd = headerEnd == std::string::npos ? std::string::npos : casesText.find('\n', headerEnd + 1);
    size_t firstLineEnd = countEnd == std::string::npos ? std::string::npos : casesText.find('\n', countEnd + 1);
    std::string deliveredLine = (firstLineEnd == std::string::npos || countEnd == std::string::npos)
                                ? "" : casesText.substr(countEnd + 1, firstLineEnd - countEnd - 1);
    bool hasArrivalTimestamp = deliveredLine.compare(0, deliveredPrefix.size(), deliveredPrefix) == 0;
    if (hasArrivalTimestamp) {
        std::stringstream timestampParser(deliveredLine.substr(deliveredPrefix.size()));
        long long timestamp = 0;
        std::string extra;
        hasArrivalTimestamp = static_cast<bool>(timestampParser >> timestamp) && timestamp > 0
                              && !(timestampParser >> extra);
    }
    check(casesText.find("7 12\n5\n") == 0 && hasArrivalTimestamp
          && contains(casesText, "104 Zain Fall 8 4 Dispatched 3 2 5 2 Waiting 10 Dispatched 11 0\n")
          && contains(casesText, "100 Imran Fever 5 1 Discharged 1 1 1 4 Waiting 1 Dispatched 2 Delivered 3 Discharged 4 0\n"),
          "saved cases.txt has the expected text: counters, active cases first, then the history");

    System* viaSlash = loadSystem("tests/", message);
    check(viaSlash != nullptr && sameSystem(*original, *viaSlash),
          "a folder name with a trailing slash works too");

    std::string m1;
    std::string m2;
    bool addedBoth = original->addEmergency(106, "Nida", "Fall", 1, 3, m1) && reloaded->addEmergency(106, "Nida", "Fall", 1, 3, m2);
    bool deliveredBoth = original->markDelivered(104, m1) && reloaded->markDelivered(104, m2);
    bool dischargedBoth = original->dischargePatient(101, m1) && reloaded->dischargePatient(101, m2);
    check(addedBoth && deliveredBoth && dischargedBoth && original->findEmergency(106)->sequence == 7
          && reloaded->findEmergency(106)->sequence == 7
          && original->findEmergency(106)->history.getHead()->data.eventNumber == 13
          && reloaded->findEmergency(106)->history.getHead()->data.eventNumber == 13
          && sameSystem(*original, *reloaded),
          "the reloaded system behaves like the original: same numbers, same deliver and discharge results");

    writeFile("tests/cases.txt", "7 12\n1\n101 Ahmed Heart_attack 3 9 Delivered 2 1 2 3 Waiting 5 Dispatched 8 Delivered 9\n");
    System* damaged = loadSystem("tests", message);
    check(damaged == nullptr && contains(message, "cases.txt line 3") && contains(message, "severity"),
          "a damaged cases.txt makes loadSystem fail, return nothing, and name the file and line");

    std::string m3;
    std::string m4;
    std::string m5;
    System* missing = loadSystem("no_such_folder", m3);
    check(missing == nullptr && contains(m3, "Cannot open file")
          && !saveSystem(*original, "no_such_folder", m4) && contains(m4, "Cannot write") && contains(m4, "Some files")
          && !saveCases(*original, "no_such_folder/cases.txt", m5) && contains(m5, "Cannot write"),
          "a missing folder: loadSystem fails, saveSystem and saveCases fail with a message");

    delete original;
    delete reloaded;
    delete viaSlash;
    delete damaged;
    delete missing;
}

int main() {
    testSampleFolder();
    testValidCases();
    testFormatTolerance();
    testMalformedCases();
    testResourceChecks();
    testSaveAndReload();

    std::remove(TMP_CASES.c_str());
    std::remove(TMP_MAP2.c_str());
    std::remove(TMP_AMB2.c_str());
    std::remove(TMP_HOS2.c_str());
    std::remove(TMP_CASES2.c_str());
    std::remove("tests/city_map.txt");
    std::remove("tests/ambulances.txt");
    std::remove("tests/hospitals.txt");
    std::remove("tests/cases.txt");

    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}