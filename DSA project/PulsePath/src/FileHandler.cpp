// ---------- File parsing helpers: line reader, tokenization, and int validation ----------

#include "FileHandler.h"
#include <climits>
#include <fstream>
#include <sstream>
using namespace std;

static const int MAX_NODES = 1000;
static const int MAX_RESOURCES = 1000;   // most ambulances or hospitals in one file
static const int MAX_WORDS = 24;         // words stored per line (longer lines are rejected)

static string intToText(int number) {
    stringstream out;
    out << number;
    return out.str();
}

static string errorAt(const string& path, int lineNumber, const string& text) {
    return path + " line " + intToText(lineNumber) + ": " + text;
}

static bool isBlankOrComment(const string& text) {
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            continue;
        }
        return c == '#';
    }
    return true;
}

// Reads a file line by line, skipping blank and comment lines
class LineReader {
private:
    ifstream file;
    int lineNumber;

public:
    LineReader() : lineNumber(0) {}

    bool open(const string& path) {
        file.open(path.c_str());
        return file.is_open();
    }

    bool nextLine(string& line) {
        string text;
        while (getline(file, text)) {
            lineNumber++;
            // Notepad can put an invisible 3-byte mark at the start of a file
            if (lineNumber == 1 && text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
                text.erase(0, 3);
            }
            if (isBlankOrComment(text)) {
                continue;
            }
            line = text;
            return true;
        }
        return false;
    }

    int getLineNumber() const { return lineNumber; }
};

// Splits a line into words. Returns how many words the line has.
// Only the first maxWords are stored.
static int splitWords(const string& line, string words[], int maxWords) {
    stringstream in(line);
    string word;
    int total = 0;
    while (in >> word) {
        if (total < maxWords) {
            words[total] = word;
        }
        total++;
    }
    return total;
}

// Accepts an optional minus sign and 1 to 9 digits. Nothing else.
static bool parseInt(const string& text, int& value) {
    size_t start = 0;
    bool negative = false;
    if (!text.empty() && text[0] == '-') {
        negative = true;
        start = 1;
    }
    size_t digits = text.size() - start;
    if (digits == 0 || digits > 9) {
        return false;
    }
    int result = 0;
    for (size_t i = start; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        result = result * 10 + (text[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

static bool parseNonNegativeLongLong(const string& text, long long& value) {
    if (text.empty()) {
        return false;
    }
    long long result = 0;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        int digit = text[i] - '0';
        if (result > (LLONG_MAX - digit) / 10) {
            return false;
        }
        result = result * 10 + digit;
    }
    value = result;
    return true;
}

// Reads the next data line and splits it into words
static bool readRecord(LineReader& reader, const string& path, const string& expected,
                       string words[], int& wordCount, string& message) {
    string line;
    if (!reader.nextLine(line)) {
        message = path + ": the file ended too early. Expected " + expected + ".";
        return false;
    }
    wordCount = splitWords(line, words, MAX_WORDS);
    return true;
}

// Reads a line that holds exactly one whole number between minimum and maximum
static bool readCount(LineReader& reader, const string& path, const string& what,
                      int minimum, int maximum, int& count, string& message) {
    string words[MAX_WORDS];
    int wordCount = 0;
    if (!readRecord(reader, path, "the " + what, words, wordCount, message)) {
        return false;
    }
    int lineNo = reader.getLineNumber();
    if (wordCount != 1 || !parseInt(words[0], count)) {
        message = errorAt(path, lineNo, "expected one whole number: the " + what + ".");
        return false;
    }
    if (count < minimum || count > maximum) {
        message = errorAt(path, lineNo, "the " + what + " must be between " + intToText(minimum)
                                        + " and " + intToText(maximum) + ".");
        return false;
    }
    return true;
}

static bool checkNoExtraData(LineReader& reader, const string& path, string& message) {
    string line;
    if (reader.nextLine(line)) {
        message = errorAt(path, reader.getLineNumber(), "unexpected extra data after the last entry.");
        return false;
    }
    return true;
}

// ---------- City map: load nodes and two-way roads from city_map.txt ----------

static bool readCityMap(Graph& graph, LineReader& reader, const string& path, string& message) {
    int nodeCount = 0;
    if (!readCount(reader, path, "number of nodes", 1, MAX_NODES, nodeCount, message)) {
        return false;
    }
    graph.reset(nodeCount);

    for (int i = 0; i < nodeCount; i++) {
        string words[MAX_WORDS];
        int wordCount = 0;
        if (!readRecord(reader, path, "the line for node " + intToText(i), words, wordCount, message)) {
            return false;
        }
        int lineNo = reader.getLineNumber();
        int id = 0;
        int x = 0;
        int y = 0;
        if (wordCount != 4 || !parseInt(words[0], id) || !parseInt(words[2], x) || !parseInt(words[3], y)) {
            message = errorAt(path, lineNo, "a node line must be: id name x y (a one-word name and three whole numbers).");
            return false;
        }
        if (id != i) {
            message = errorAt(path, lineNo, "expected node number " + intToText(i) + " but found "
                                            + intToText(id) + ". Nodes must be listed in order, starting from 0.");
            return false;
        }
        if (x < 0 || y < 0) {
            message = errorAt(path, lineNo, "node coordinates cannot be negative.");
            return false;
        }
        graph.setNodeInfo(i, words[1], x, y);
    }

    int maxRoads = nodeCount * (nodeCount - 1) / 2;
    int roadCount = 0;
    if (!readCount(reader, path, "number of roads", 0, maxRoads, roadCount, message)) {
        return false;
    }

    for (int i = 1; i <= roadCount; i++) {
        string words[MAX_WORDS];
        int wordCount = 0;
        if (!readRecord(reader, path, "the line for road " + intToText(i), words, wordCount, message)) {
            return false;
        }
        int lineNo = reader.getLineNumber();
        int a = 0;
        int b = 0;
        int length = 0;
        bool formatOk = wordCount == 3
                        && parseInt(words[0], a) && parseInt(words[1], b) && parseInt(words[2], length);
        if (!formatOk) {
            message = errorAt(path, lineNo, "a road line must be: nodeA nodeB length.");
            return false;
        }
        if (!graph.isValidNode(a) || !graph.isValidNode(b)) {
            message = errorAt(path, lineNo, "a road uses a node number that does not exist (nodes are 0 to "
                                            + intToText(nodeCount - 1) + ").");
            return false;
        }
        if (a == b) {
            message = errorAt(path, lineNo, "a road cannot start and end at the same node.");
            return false;
        }
        if (length <= 0) {
            message = errorAt(path, lineNo, "road length must be greater than 0.");
            return false;
        }
        if (graph.roadExists(a, b)) {
            message = errorAt(path, lineNo, "road " + intToText(a) + "-" + intToText(b) + " is listed twice.");
            return false;
        }
        graph.addRoad(a, b, length);
    }

    if (!checkNoExtraData(reader, path, message)) {
        return false;
    }
    message = "Loaded " + intToText(nodeCount) + " nodes and " + intToText(graph.countRoads())
              + " roads from " + path + ".";
    return true;
}

bool loadCityMap(System& sys, const string& path, string& message) {
    if (sys.getGraph().getNodeCount() != 0) {
        message = "The city map can only be loaded into a new, empty system.";
        return false;
    }
    LineReader reader;
    if (!reader.open(path)) {
        message = "Cannot open file: " + path;
        return false;
    }
    if (!readCityMap(sys.getGraph(), reader, path, message)) {
        sys.getGraph().reset(0);     // do not keep a half-built map
        return false;
    }
    return true;
}

// ---------- Ambulances: load fleet state from ambulances.txt ----------

bool loadAmbulances(System& sys, const string& path, string& message) {
    if (sys.getGraph().getNodeCount() == 0) {
        message = "Load the city map before the ambulances.";
        return false;
    }
    LineReader reader;
    if (!reader.open(path)) {
        message = "Cannot open file: " + path;
        return false;
    }
    int count = 0;
    if (!readCount(reader, path, "number of ambulances", 0, MAX_RESOURCES, count, message)) {
        return false;
    }

    for (int i = 1; i <= count; i++) {
        string words[MAX_WORDS];
        int wordCount = 0;
        if (!readRecord(reader, path, "the line for ambulance " + intToText(i), words, wordCount, message)) {
            return false;
        }
        int lineNo = reader.getLineNumber();
        int id = 0;
        int location = 0;
        int freeFlag = 0;
        if (wordCount != 3 || !parseInt(words[0], id) || !parseInt(words[1], location)
            || !parseInt(words[2], freeFlag)) {
            message = errorAt(path, lineNo, "an ambulance line must be: id location free (three whole numbers).");
            return false;
        }
        if (id <= 0) {
            message = errorAt(path, lineNo, "ambulance ID must be a positive number.");
            return false;
        }
        if (!sys.getGraph().isValidNode(location)) {
            message = errorAt(path, lineNo, "ambulance location is not a node on the map.");
            return false;
        }
        if (freeFlag != 0 && freeFlag != 1) {
            message = errorAt(path, lineNo, "free must be 1 (free) or 0 (busy).");
            return false;
        }
        if (sys.findAmbulance(id) != nullptr) {
            message = errorAt(path, lineNo, "ambulance ID " + intToText(id) + " is listed twice.");
            return false;
        }
        if (!sys.addAmbulance(id, location, freeFlag == 1)) {
            message = errorAt(path, lineNo, "the ambulance could not be added.");
            return false;
        }
    }

    if (!checkNoExtraData(reader, path, message)) {
        return false;
    }
    message = "Loaded " + intToText(count) + " ambulances from " + path + ".";
    return true;
}

// ---------- Hospitals: load hospital capacity & beds from hospitals.txt ----------

bool loadHospitals(System& sys, const string& path, string& message) {
    if (sys.getGraph().getNodeCount() == 0) {
        message = "Load the city map before the hospitals.";
        return false;
    }
    LineReader reader;
    if (!reader.open(path)) {
        message = "Cannot open file: " + path;
        return false;
    }
    int count = 0;
    if (!readCount(reader, path, "number of hospitals", 0, MAX_RESOURCES, count, message)) {
        return false;
    }

    for (int i = 1; i <= count; i++) {
        string words[MAX_WORDS];
        int wordCount = 0;
        if (!readRecord(reader, path, "the line for hospital " + intToText(i), words, wordCount, message)) {
            return false;
        }
        int lineNo = reader.getLineNumber();
        int id = 0;
        int location = 0;
        int totalBeds = 0;
        int availableBeds = 0;
        if (wordCount != 4 || !parseInt(words[0], id) || !parseInt(words[1], location)
            || !parseInt(words[2], totalBeds) || !parseInt(words[3], availableBeds)) {
            message = errorAt(path, lineNo, "a hospital line must be: id location totalBeds availableBeds.");
            return false;
        }
        if (id <= 0) {
            message = errorAt(path, lineNo, "hospital ID must be a positive number.");
            return false;
        }
        if (!sys.getGraph().isValidNode(location)) {
            message = errorAt(path, lineNo, "hospital location is not a node on the map.");
            return false;
        }
        if (totalBeds <= 0) {
            message = errorAt(path, lineNo, "total beds must be greater than 0.");
            return false;
        }
        if (availableBeds < 0 || availableBeds > totalBeds) {
            message = errorAt(path, lineNo, "available beds must be between 0 and the total beds.");
            return false;
        }
        if (sys.findHospital(id) != nullptr) {
            message = errorAt(path, lineNo, "hospital ID " + intToText(id) + " is listed twice.");
            return false;
        }
        if (!sys.addHospital(id, location, totalBeds, availableBeds)) {
            message = errorAt(path, lineNo, "the hospital could not be added.");
            return false;
        }
    }

    if (!checkNoExtraData(reader, path, message)) {
        return false;
    }
    message = "Loaded " + intToText(count) + " hospitals from " + path + ".";
    return true;
}

// ---------- Saving: write map, ambulances, and hospitals back to disk ----------

static bool openForWriting(ofstream& file, const string& path, string& message) {
    file.open(path.c_str());
    if (!file.is_open()) {
        message = "Cannot write to file: " + path + " (check that the folder exists).";
        return false;
    }
    return true;
}

static bool closeAfterWriting(ofstream& file, const string& path, string& message) {
    file.close();
    if (file.fail()) {
        message = "Error while writing file: " + path;
        return false;
    }
    return true;
}

// A saved name must be one word and never empty, or the file could not be loaded again
static string toOneWord(const string& name, int nodeNumber) {
    if (name.empty()) {
        return "Node_" + intToText(nodeNumber);
    }
    string result = name;
    for (size_t i = 0; i < result.size(); i++) {
        char c = result[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            result[i] = '_';
        }
    }
    return result;
}

bool saveCityMap(const System& sys, const string& path, string& message) {
    const Graph& graph = sys.getGraph();
    int nodeCount = graph.getNodeCount();
    if (nodeCount == 0) {
        message = "There is no city map to save.";
        return false;
    }
    ofstream file;
    if (!openForWriting(file, path, message)) {
        return false;
    }

    file << nodeCount << "\n";
    for (int i = 0; i < nodeCount; i++) {
        const MapNode& node = graph.getNodeInfo(i);
        file << i << " " << toOneWord(node.name, i) << " " << node.x << " " << node.y << "\n";
    }
    file << graph.countRoads() << "\n";
    // Looping over node pairs writes the roads in a fixed order, each road once
    for (int a = 0; a < nodeCount; a++) {
        for (int b = a + 1; b < nodeCount; b++) {
            if (graph.roadExists(a, b)) {
                file << a << " " << b << " " << graph.getRoadLength(a, b) << "\n";
            }
        }
    }

    if (!closeAfterWriting(file, path, message)) {
        return false;
    }
    message = "Saved " + intToText(nodeCount) + " nodes and " + intToText(graph.countRoads())
              + " roads to " + path + ".";
    return true;
}

bool saveAmbulances(const System& sys, const string& path, string& message) {
    ofstream file;
    if (!openForWriting(file, path, message)) {
        return false;
    }
    LinkedList<int> ids;
    sys.getAmbulanceIds(ids);
    file << ids.size() << "\n";
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Ambulance* ambulance = sys.findAmbulance(current->data);
        file << ambulance->id << " " << ambulance->location << " " << (ambulance->isFree ? 1 : 0) << "\n";
    }
    if (!closeAfterWriting(file, path, message)) {
        return false;
    }
    message = "Saved " + intToText(ids.size()) + " ambulances to " + path + ".";
    return true;
}

bool saveHospitals(const System& sys, const string& path, string& message) {
    ofstream file;
    if (!openForWriting(file, path, message)) {
        return false;
    }
    LinkedList<int> ids;
    sys.getHospitalIds(ids);
    file << ids.size() << "\n";
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Hospital* hospital = sys.findHospital(current->data);
        file << hospital->id << " " << hospital->location << " " << hospital->totalBeds << " "
             << hospital->availableBeds << "\n";
    }
    if (!closeAfterWriting(file, path, message)) {
        return false;
    }
    message = "Saved " + intToText(ids.size()) + " hospitals to " + path + ".";
    return true;
}

// ---------- Cases: load & save emergency cases and their status histories ----------

static const int MAX_CASES = 100000;

static bool statusFromWord(const string& word, CaseStatus& status) {
    if (word == "Waiting") {
        status = WAITING;
        return true;
    }
    if (word == "Dispatched") {
        status = DISPATCHED;
        return true;
    }
    if (word == "Delivered") {
        status = DELIVERED;
        return true;
    }
    if (word == "Discharged") {
        status = DISCHARGED;
        return true;
    }
    return false;
}

// Reads one case line, checks everything about it, and stores it in the system
static bool readCaseLine(System& sys, LineReader& reader, const string& path, int caseNumber,
                         int nextSequence, int eventCounter,
                         AVLTree<int>& usedSequences, AVLTree<int>& usedEvents, string& message) {
    string words[MAX_WORDS];
    int wordCount = 0;
    if (!readRecord(reader, path, "the line for case " + intToText(caseNumber), words, wordCount, message)) {
        return false;
    }
    int lineNo = reader.getLineNumber();
    string formatHelp = "a case line must be: id name type location severity status ambulanceId "
                             "hospitalId sequence historyCount, then a status and an event number "
                             "for each history entry, optionally followed by the hospital arrival timestamp.";

    int id = 0;
    int location = 0;
    int severity = 0;
    int ambulanceId = 0;
    int hospitalId = 0;
    int sequence = 0;
    int historyCount = 0;
    CaseStatus status = WAITING;
    if (wordCount < 10 || !parseInt(words[0], id) || !parseInt(words[3], location)
        || !parseInt(words[4], severity) || !parseInt(words[6], ambulanceId)
        || !parseInt(words[7], hospitalId) || !parseInt(words[8], sequence)
        || !parseInt(words[9], historyCount)) {
        message = errorAt(path, lineNo, formatHelp);
        return false;
    }
    if (!statusFromWord(words[5], status)) {
        message = errorAt(path, lineNo, "status must be Waiting, Dispatched, Delivered or Discharged.");
        return false;
    }
    // Waiting has 1 history entry, Dispatched 2, Delivered 3, Discharged 4
    int expectedEntries = static_cast<int>(status) + 1;
    if (historyCount != expectedEntries) {
        message = errorAt(path, lineNo, "a " + statusToString(status) + " case must have a history length of "
                                        + intToText(expectedEntries) + ".");
        return false;
    }
    int historyWordCount = 10 + 2 * historyCount;
    if (wordCount != historyWordCount && wordCount != historyWordCount + 1) {
        message = errorAt(path, lineNo, formatHelp);
        return false;
    }
    long long deliveredAt = 0;
    if (wordCount == historyWordCount + 1
        && (!parseNonNegativeLongLong(words[historyWordCount], deliveredAt)
            || (status < DELIVERED && deliveredAt != 0))) {
        message = errorAt(path, lineNo, "hospital arrival timestamp must be a non-negative whole number and "
                                        "can only be set for a Delivered or Discharged case.");
        return false;
    }

    if (id <= 0) {
        message = errorAt(path, lineNo, "case ID must be a positive number.");
        return false;
    }
    if (sys.findEmergency(id) != nullptr) {
        message = errorAt(path, lineNo, "case ID " + intToText(id) + " is listed twice.");
        return false;
    }
    if (!sys.getGraph().isValidNode(location)) {
        message = errorAt(path, lineNo, "patient location is not a node on the map.");
        return false;
    }
    if (severity < 1 || severity > 5) {
        message = errorAt(path, lineNo, "severity must be between 1 and 5.");
        return false;
    }
    if (sequence < 1 || sequence >= nextSequence) {
        message = errorAt(path, lineNo, "arrival number must be between 1 and " + intToText(nextSequence - 1)
                                        + " (one less than the next arrival number).");
        return false;
    }
    if (usedSequences.contains(sequence)) {
        message = errorAt(path, lineNo, "arrival number " + intToText(sequence)
                                        + " is already used by another case.");
        return false;
    }
    if (status == WAITING) {
        if (ambulanceId != NO_ID || hospitalId != NO_ID) {
            message = errorAt(path, lineNo, "a Waiting case cannot have an ambulance or hospital (both must be -1).");
            return false;
        }
    } else {
        if (sys.findAmbulance(ambulanceId) == nullptr) {
            message = errorAt(path, lineNo, "ambulance " + intToText(ambulanceId) + " does not exist.");
            return false;
        }
        if (sys.findHospital(hospitalId) == nullptr) {
            message = errorAt(path, lineNo, "hospital " + intToText(hospitalId) + " does not exist.");
            return false;
        }
    }

    Emergency emergency(id, words[1], words[2], location, severity, sequence);
    emergency.ambulanceId = ambulanceId;
    emergency.hospitalId = hospitalId;
    emergency.status = status;
    emergency.deliveredAt = deliveredAt;

    int previousEvent = 0;
    for (int k = 0; k < historyCount; k++) {
        CaseStatus entryStatus = WAITING;
        int eventNumber = 0;
        if (!statusFromWord(words[10 + 2 * k], entryStatus) || static_cast<int>(entryStatus) != k) {
            message = errorAt(path, lineNo, "history entry " + intToText(k + 1) + " should be "
                                            + statusToString(static_cast<CaseStatus>(k)) + ".");
            return false;
        }
        if (!parseInt(words[11 + 2 * k], eventNumber) || eventNumber < 1 || eventNumber > eventCounter) {
            message = errorAt(path, lineNo, "event numbers must be whole numbers between 1 and the event counter ("
                                            + intToText(eventCounter) + ").");
            return false;
        }
        if (eventNumber <= previousEvent) {
            message = errorAt(path, lineNo, "event numbers inside one case must keep increasing.");
            return false;
        }
        if (usedEvents.contains(eventNumber)) {
            message = errorAt(path, lineNo, "event number " + intToText(eventNumber)
                                            + " is already used by another case.");
            return false;
        }
        usedEvents.insert(eventNumber, 0);
        emergency.history.insertAtTail(StatusEntry(entryStatus, eventNumber));
        previousEvent = eventNumber;
    }

    usedSequences.insert(sequence, 0);
    if (!sys.restoreCase(emergency)) {
        message = errorAt(path, lineNo, "the case could not be added.");
        return false;
    }
    return true;
}

static void addToCounter(HashTable<int>& counters, int key) {
    int* value = counters.find(key);
    if (value != nullptr) {
        (*value)++;
    } else {
        counters.insert(key, 1);
    }
}

static int readCounter(const HashTable<int>& counters, int key) {
    const int* value = counters.find(key);
    if (value == nullptr) {
        return 0;
    }
    return *value;
}

// After all cases are loaded: do the ambulances and beds agree with them?
static bool checkCasesAgainstResources(const System& sys, const string& path, string& message) {
    HashTable<int> ambulanceUse;    // ambulance ID -> number of Dispatched cases using it
    HashTable<int> hospitalUse;     // hospital ID -> number of Dispatched and Delivered cases in it

    LinkedList<int> caseIds;
    sys.getActiveCaseIds(caseIds);
    for (ListNode<int>* current = caseIds.getHead(); current != nullptr; current = current->next) {
        const Emergency* emergency = sys.findEmergency(current->data);
        if (emergency->status == DISPATCHED) {
            addToCounter(ambulanceUse, emergency->ambulanceId);
            addToCounter(hospitalUse, emergency->hospitalId);
        } else if (emergency->status == DELIVERED) {
            addToCounter(hospitalUse, emergency->hospitalId);
        }
    }

    LinkedList<int> ambulanceIds;
    sys.getAmbulanceIds(ambulanceIds);
    for (ListNode<int>* current = ambulanceIds.getHead(); current != nullptr; current = current->next) {
        const Ambulance* ambulance = sys.findAmbulance(current->data);
        int uses = readCounter(ambulanceUse, ambulance->id);
        if (uses > 1) {
            message = path + ": ambulance " + intToText(ambulance->id) + " is assigned to "
                      + intToText(uses) + " Dispatched cases, but one ambulance can serve only one.";
            return false;
        }
        if (!ambulance->isFree && uses == 0) {
            message = path + ": ambulance " + intToText(ambulance->id)
                      + " is marked busy but no Dispatched case uses it.";
            return false;
        }
        if (ambulance->isFree && uses == 1) {
            message = path + ": ambulance " + intToText(ambulance->id)
                      + " is marked free but a Dispatched case uses it.";
            return false;
        }
    }

    LinkedList<int> hospitalIds;
    sys.getHospitalIds(hospitalIds);
    for (ListNode<int>* current = hospitalIds.getHead(); current != nullptr; current = current->next) {
        const Hospital* hospital = sys.findHospital(current->data);
        int needed = readCounter(hospitalUse, hospital->id);
        int occupied = hospital->totalBeds - hospital->availableBeds;
        if (needed > occupied) {
            message = path + ": hospital " + intToText(hospital->id) + " has too few occupied beds: "
                      + intToText(needed) + " Dispatched or Delivered cases need a bed, but only "
                      + intToText(occupied) + " beds are occupied.";
            return false;
        }
    }
    return true;
}

bool loadCases(System& sys, const string& path, string& message) {
    if (sys.getGraph().getNodeCount() == 0) {
        message = "Load the city map before the cases.";
        return false;
    }
    if (sys.getActiveCount() != 0 || sys.getDischargedCount() != 0
        || sys.getNextSequence() != 1 || sys.getEventCounter() != 0) {
        message = "Cases can only be loaded into a system that has no cases yet.";
        return false;
    }
    LineReader reader;
    if (!reader.open(path)) {
        message = "Cannot open file: " + path;
        return false;
    }

    string words[MAX_WORDS];
    int wordCount = 0;
    if (!readRecord(reader, path, "the line with the next arrival number and the event counter",
                    words, wordCount, message)) {
        return false;
    }
    int lineNo = reader.getLineNumber();
    int nextSequence = 0;
    int eventCounter = 0;
    if (wordCount != 2 || !parseInt(words[0], nextSequence) || !parseInt(words[1], eventCounter)) {
        message = errorAt(path, lineNo, "expected two whole numbers: the next arrival number and the event counter.");
        return false;
    }
    if (nextSequence < 1) {
        message = errorAt(path, lineNo, "the next arrival number must be at least 1.");
        return false;
    }
    if (eventCounter < 0) {
        message = errorAt(path, lineNo, "the event counter cannot be negative.");
        return false;
    }

    int count = 0;
    if (!readCount(reader, path, "number of cases", 0, MAX_CASES, count, message)) {
        return false;
    }

    AVLTree<int> usedSequences;
    AVLTree<int> usedEvents;
    for (int i = 1; i <= count; i++) {
        if (!readCaseLine(sys, reader, path, i, nextSequence, eventCounter, usedSequences, usedEvents, message)) {
            return false;
        }
    }
    if (!checkNoExtraData(reader, path, message)) {
        return false;
    }
    if (!checkCasesAgainstResources(sys, path, message)) {
        return false;
    }

    sys.setCounters(nextSequence, eventCounter);
    message = "Loaded " + intToText(count) + " cases (" + intToText(sys.getWaitingCount()) + " waiting, "
              + intToText(sys.getActiveCount()) + " active, " + intToText(sys.getDischargedCount())
              + " discharged) from " + path + ".";
    return true;
}

static void writeCaseLines(ofstream& file, const System& sys, const LinkedList<int>& ids) {
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Emergency* emergency = sys.findEmergency(current->data);
        file << emergency->id << " " << emergency->patientName << " " << emergency->emergencyType << " "
             << emergency->location << " " << emergency->severity << " " << statusToString(emergency->status)
             << " " << emergency->ambulanceId << " " << emergency->hospitalId << " " << emergency->sequence
             << " " << emergency->history.size();
        for (ListNode<StatusEntry>* entry = emergency->history.getHead(); entry != nullptr; entry = entry->next) {
            file << " " << statusToString(entry->data.status) << " " << entry->data.eventNumber;
        }
        file << " " << emergency->deliveredAt;
        file << "\n";
    }
}

bool saveCases(const System& sys, const string& path, string& message) {
    ofstream file;
    if (!openForWriting(file, path, message)) {
        return false;
    }
    LinkedList<int> activeIds;
    LinkedList<int> dischargedIds;
    sys.getActiveCaseIds(activeIds);
    sys.getDischargedIds(dischargedIds);
    int total = activeIds.size() + dischargedIds.size();

    file << sys.getNextSequence() << " " << sys.getEventCounter() << "\n";
    file << total << "\n";
    writeCaseLines(file, sys, activeIds);
    writeCaseLines(file, sys, dischargedIds);

    if (!closeAfterWriting(file, path, message)) {
        return false;
    }
    message = "Saved " + intToText(total) + " cases to " + path + ".";
    return true;
}

// ---------- Whole system: atomic folder load & save of all 4 data files ----------

static string joinPath(const string& folder, const string& fileName) {
    if (folder.empty()) {
        return fileName;
    }
    char last = folder[folder.size() - 1];
    if (last == '/' || last == '\\') {
        return folder + fileName;
    }
    return folder + "/" + fileName;
}

System* loadSystem(const string& folder, string& message) {
    System* sys = new System();
    bool ok = loadCityMap(*sys, joinPath(folder, "city_map.txt"), message)
              && loadAmbulances(*sys, joinPath(folder, "ambulances.txt"), message)
              && loadHospitals(*sys, joinPath(folder, "hospitals.txt"), message)
              && loadCases(*sys, joinPath(folder, "cases.txt"), message);
    if (!ok) {
        delete sys;
        return nullptr;
    }
    message = "Loaded the city map, " + intToText(sys->getAmbulanceCount()) + " ambulances, "
              + intToText(sys->getHospitalCount()) + " hospitals and "
              + intToText(sys->getActiveCount() + sys->getDischargedCount()) + " cases from " + folder + ".";
    return sys;
}

bool saveSystem(const System& sys, const string& folder, string& message) {
    bool ok = saveCityMap(sys, joinPath(folder, "city_map.txt"), message)
              && saveAmbulances(sys, joinPath(folder, "ambulances.txt"), message)
              && saveHospitals(sys, joinPath(folder, "hospitals.txt"), message)
              && saveCases(sys, joinPath(folder, "cases.txt"), message);
    if (!ok) {
        message += " Some files may already have been saved.";
        return false;
    }
    message = "Saved the whole system to " + folder + ".";
    return true;
}