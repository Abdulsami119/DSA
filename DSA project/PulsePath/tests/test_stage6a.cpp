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

const std::string TMP_MAP = "tmp_stage6a_map.txt";
const std::string TMP_AMB = "tmp_stage6a_ambulances.txt";
const std::string TMP_HOS = "tmp_stage6a_hospitals.txt";
const std::string TMP_MAP2 = "tmp_stage6a_map2.txt";
const std::string TMP_AMB2 = "tmp_stage6a_ambulances2.txt";
const std::string TMP_HOS2 = "tmp_stage6a_hospitals2.txt";

// 4 nodes (0 to 3). Roads: 0-1 (5), 1-2 (7), 2-3 (9)
const std::string NODES4 = "4\n0 A 10 20\n1 B 30 40\n2 C 50 60\n3 D 70 80\n";
const std::string VALID_MAP = NODES4 + "3\n0 1 5\n1 2 7\n2 3 9\n";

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

void loadValidMap(System& sys) {
    writeFile(TMP_MAP, VALID_MAP);
    std::string message;
    loadCityMap(sys, TMP_MAP, message);
}

// True if loading the text as a map fails with a message containing expectedPart
// and leaves no half-built map behind
bool mapFails(const std::string& content, const std::string& expectedPart) {
    writeFile(TMP_MAP, content);
    System sys;
    std::string message;
    bool loaded = loadCityMap(sys, TMP_MAP, message);
    return !loaded && contains(message, expectedPart) && sys.getGraph().getNodeCount() == 0;
}

bool ambulancesFail(const std::string& content, const std::string& expectedPart) {
    System sys;
    loadValidMap(sys);
    writeFile(TMP_AMB, content);
    std::string message;
    bool loaded = loadAmbulances(sys, TMP_AMB, message);
    return !loaded && contains(message, expectedPart);
}

bool hospitalsFail(const std::string& content, const std::string& expectedPart) {
    System sys;
    loadValidMap(sys);
    writeFile(TMP_HOS, content);
    std::string message;
    bool loaded = loadHospitals(sys, TMP_HOS, message);
    return !loaded && contains(message, expectedPart);
}

void testSampleFiles() {
    std::cout << "--- Sample data files ---" << std::endl;
    System sys;
    std::string message;

    bool mapOk = loadCityMap(sys, "data/city_map.txt", message);
    check(mapOk && contains(message, "18 nodes and 31 roads") && sys.getGraph().getNodeCount() == 18
          && sys.getGraph().countRoads() == 31 && sys.getGraph().getNodeInfo(17).name == "Remote_Village"
          && sys.getGraph().getRoadLength(0, 1) == 6,
          "data/city_map.txt loads: 18 nodes and 31 roads");

    bool ambOk = loadAmbulances(sys, "data/ambulances.txt", message);
    check(ambOk && sys.getAmbulanceCount() == 3 && sys.findAmbulance(1)->location == 1
          && sys.findAmbulance(2)->location == 4 && sys.findAmbulance(3)->location == 8
          && sys.findAmbulance(1)->isFree && sys.findAmbulance(2)->isFree && sys.findAmbulance(3)->isFree,
          "data/ambulances.txt loads: 3 free ambulances at nodes 1, 4 and 8");

    bool hosOk = loadHospitals(sys, "data/hospitals.txt", message);
    check(hosOk && sys.getHospitalCount() == 3 && sys.findHospital(1)->location == 2
          && sys.findHospital(1)->totalBeds == 10 && sys.findHospital(1)->availableBeds == 6
          && sys.findHospital(2)->location == 7 && sys.findHospital(3)->location == 12
          && sys.findHospital(3)->availableBeds == 2,
          "data/hospitals.txt loads: 3 hospitals at nodes 2, 7 and 12 with their beds");

    DispatchInfo info;
    check(sys.addEmergency(1, "Ali", "Cardiac", 3, 4, message) && sys.dispatchNext(info, message)
          && info.ambulanceId == 2 && info.ambulanceDistance == 6
          && info.hospitalId == 1 && info.hospitalDistance == 6,
          "the loaded data supports a dispatch: a case at node 3 gets ambulance 2 and hospital 1");
}

void testSaveAndReload() {
    std::cout << "--- Saving and reloading ---" << std::endl;
    System original;
    std::string message;
    loadCityMap(original, "data/city_map.txt", message);
    loadAmbulances(original, "data/ambulances.txt", message);
    loadHospitals(original, "data/hospitals.txt", message);
    original.addEmergency(1, "Ali", "Cardiac", 3, 4, message);
    DispatchInfo info;
    original.dispatchNext(info, message);     // ambulance 2 becomes busy, hospital 1 loses a bed

    bool saved = saveCityMap(original, TMP_MAP, message) && contains(message, "Saved")
                 && saveAmbulances(original, TMP_AMB, message) && contains(message, "Saved")
                 && saveHospitals(original, TMP_HOS, message) && contains(message, "Saved");
    check(saved, "map, ambulances and hospitals are saved");

    System reloaded;
    bool loaded = loadCityMap(reloaded, TMP_MAP, message) && loadAmbulances(reloaded, TMP_AMB, message)
                  && loadHospitals(reloaded, TMP_HOS, message);
    check(loaded && sameMap(original.getGraph(), reloaded.getGraph()),
          "reloaded map equals the original");
    check(loaded && !reloaded.findAmbulance(2)->isFree && reloaded.findAmbulance(2)->location == 4
          && reloaded.findAmbulance(1)->isFree && reloaded.findAmbulance(3)->isFree,
          "reloaded ambulances: ambulance 2 is still busy, the others free");
    check(loaded && reloaded.findHospital(1)->availableBeds == 5 && reloaded.findHospital(1)->totalBeds == 10
          && reloaded.findHospital(2)->availableBeds == 5 && reloaded.findHospital(3)->availableBeds == 2,
          "reloaded hospitals: hospital 1 has 5 of 10 beds free, the others unchanged");

    saveCityMap(reloaded, TMP_MAP2, message);
    saveAmbulances(reloaded, TMP_AMB2, message);
    saveHospitals(reloaded, TMP_HOS2, message);
    check(readFile(TMP_MAP) == readFile(TMP_MAP2) && readFile(TMP_AMB) == readFile(TMP_AMB2)
          && readFile(TMP_HOS) == readFile(TMP_HOS2),
          "saving the reloaded system gives exactly the same three files");

    std::string mapText = readFile(TMP_MAP);
    check(mapText.find("18\n0 Central_Square 400 300\n") == 0 && contains(mapText, "0 1 6\n")
          && contains(mapText, "9 17 8\n") && contains(mapText, "3 11 5\n"),
          "saved map file has the expected text");
}

void testBadMaps() {
    std::cout << "--- Malformed city maps ---" << std::endl;
    System none;
    std::string message;
    check(!loadCityMap(none, "no_such_file_map.txt", message) && contains(message, "Cannot open file")
          && none.getGraph().getNodeCount() == 0, "missing file is reported");
    check(mapFails("", "ended too early"), "empty file");
    check(mapFails("abc\n", "number of nodes"), "node count is not a number");
    check(mapFails("0\n", "between 1 and 1000"), "node count 0");
    check(mapFails("5000\n", "between 1 and 1000"), "node count too large");
    check(mapFails("3 4\n", "expected one whole number"), "two numbers on the node count line");
    check(mapFails("4\n0 A 10 20\n1 B 30 40\n", "ended too early"), "file ends inside the node list");
    check(mapFails("4\n0 A 10 20\n2 B 30 40\n", "in order"), "node numbers out of order");
    check(mapFails("4\n0 A 10 20\n1 B x 40\n", "a node line must be"), "letter instead of a coordinate");
    check(mapFails("4\n0 A -10 20\n", "cannot be negative"), "negative coordinate");
    check(mapFails("4\n0 A 10\n", "a node line must be"), "node line with too few fields");
    check(mapFails(NODES4 + "7\n", "between 0 and 6"), "more roads than 4 nodes can have");
    check(mapFails(NODES4 + "1\n0 9 5\n", "does not exist"), "road to a node that does not exist");
    check(mapFails(NODES4 + "1\n0 1 0\n", "length must be"), "road length 0");
    check(mapFails(NODES4 + "1\n2 2 5\n", "same node"), "road from a node to itself");
    check(mapFails(NODES4 + "2\n0 1 5\n1 0 6\n", "twice"), "the same road listed twice");
    check(mapFails(NODES4 + "1\n0 1 5 extra\n", "a road line must be"), "road line with extra token");
    check(mapFails(NODES4 + "3\n0 1 5\n1 2 7\n", "ended too early"), "fewer road lines than the road count");
    check(mapFails(NODES4 + "1\n0 1 5\n2 3 4\n", "extra data"), "extra line after the last road");
    check(mapFails("2\n\n0 A 1 1\n# note\n1 B 2 2\n1\n0 5 3\n", "line 7"),
          "error message gives the real line number, counting blank and comment lines");
}

void testFormatTolerance() {
    std::cout << "--- Formatting tolerance ---" << std::endl;
    std::string text =
        "\xEF\xBB\xBF# city with a byte order mark and comments\r\n"
        "\r\n"
        "3\r\n"
        "0 A 10 20\r\n"
        "   # comment in the middle\r\n"
        "1\tB\t30   40\r\n"
        "2 C 50 60\r\n"
        "\r\n"
        "2\r\n"
        "0 1 5\r\n"
        "1 2 7   \r\n"
        "\r\n"
        "# the end\r\n";
    writeFile(TMP_MAP, text);
    System sys;
    std::string message;
    bool loaded = loadCityMap(sys, TMP_MAP, message);
    check(loaded && sys.getGraph().getNodeCount() == 3 && sys.getGraph().countRoads() == 2,
          "Windows line endings, byte order mark, comments, blank lines, tabs and extra spaces are accepted");
    check(loaded && sys.getGraph().getNodeInfo(1).name == "B" && sys.getGraph().getNodeInfo(1).x == 30
          && sys.getGraph().getNodeInfo(1).y == 40 && sys.getGraph().getRoadLength(0, 1) == 5
          && sys.getGraph().getRoadLength(1, 2) == 7,
          "values are read correctly");
}

void testBadAmbulances() {
    std::cout << "--- Malformed ambulance files ---" << std::endl;
    std::string message;

    System noMap;
    writeFile(TMP_AMB, "1\n1 0 1\n");
    check(!loadAmbulances(noMap, TMP_AMB, message) && contains(message, "city map"),
          "ambulances cannot be loaded before the city map");

    System withMap;
    loadValidMap(withMap);
    check(!loadAmbulances(withMap, "no_such_file_ambulances.txt", message) && contains(message, "Cannot open file"),
          "missing file is reported");
    check(ambulancesFail("2\n1 0 1\n", "ended too early"), "fewer lines than the count");
    check(ambulancesFail("1\n1 0 1\n2 1 1\n", "extra data"), "more lines than the count");
    check(ambulancesFail("1\n0 1 1\n", "positive"), "ambulance ID 0");
    check(ambulancesFail("1\n1 9 1\n", "not a node"), "ambulance at a node that does not exist");
    check(ambulancesFail("1\n1 1 2\n", "free must be 1"), "free flag 2");
    check(ambulancesFail("2\n1 0 1\n1 1 1\n", "twice"), "duplicate ambulance ID");
    check(ambulancesFail("1\n1 2\n", "an ambulance line must be"), "ambulance line with a missing field");
}

void testBadHospitals() {
    std::cout << "--- Malformed hospital files ---" << std::endl;
    std::string message;

    System noMap;
    writeFile(TMP_HOS, "1\n1 0 10 5\n");
    check(!loadHospitals(noMap, TMP_HOS, message) && contains(message, "city map"),
          "hospitals cannot be loaded before the city map");
    check(hospitalsFail("1\n-3 1 10 5\n", "positive"), "negative hospital ID");
    check(hospitalsFail("1\n1 9 10 5\n", "not a node"), "hospital at a node that does not exist");
    check(hospitalsFail("1\n1 1 0 0\n", "total beds"), "hospital with 0 total beds");
    check(hospitalsFail("1\n1 1 5 6\n", "available beds"), "more available beds than total beds");
    check(hospitalsFail("2\n1 1 5 5\n1 2 5 5\n", "twice"), "duplicate hospital ID");
    check(hospitalsFail("1\n1 1 5\n", "a hospital line must be"), "hospital line with a missing field");
}

void testSaveProblems() {
    std::cout << "--- Saving problems and misuse ---" << std::endl;
    std::string message;

    System sys;
    loadValidMap(sys);
    std::string m1;
    std::string m2;
    std::string m3;
    check(!saveCityMap(sys, "no_such_folder/map.txt", m1) && contains(m1, "Cannot write")
          && !saveAmbulances(sys, "no_such_folder/a.txt", m2) && contains(m2, "Cannot write")
          && !saveHospitals(sys, "no_such_folder/h.txt", m3) && contains(m3, "Cannot write"),
          "saving into a folder that does not exist fails with a message");

    writeFile(TMP_MAP, VALID_MAP);
    check(!loadCityMap(sys, TMP_MAP, message) && contains(message, "new, empty system")
          && sys.getGraph().getNodeCount() == 4,
          "a map cannot be loaded over an existing map, and the existing map is kept");

    System odd;
    odd.getGraph().reset(2);
    odd.getGraph().setNodeInfo(0, "Big Hall", 5, 6);
    odd.getGraph().addRoad(0, 1, 3);
    System back;
    check(saveCityMap(odd, TMP_MAP, message) && loadCityMap(back, TMP_MAP, message)
          && back.getGraph().getNodeInfo(0).name == "Big_Hall" && back.getGraph().getNodeInfo(1).name == "Node_1"
          && back.getGraph().getRoadLength(0, 1) == 3,
          "a name with a space and an empty name are made safe, so the saved file loads again");

    System empty;
    check(!saveCityMap(empty, TMP_MAP, message) && contains(message, "no city map"),
          "saving a system with no map is refused");
}

int main() {
    testSampleFiles();
    testSaveAndReload();
    testBadMaps();
    testFormatTolerance();
    testBadAmbulances();
    testBadHospitals();
    testSaveProblems();

    std::remove(TMP_MAP.c_str());
    std::remove(TMP_AMB.c_str());
    std::remove(TMP_HOS.c_str());
    std::remove(TMP_MAP2.c_str());
    std::remove(TMP_AMB2.c_str());
    std::remove(TMP_HOS2.c_str());

    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}