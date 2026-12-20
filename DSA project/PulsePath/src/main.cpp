// ---------- Console UI: interactive CLI entry point & text formatting helpers ----------

#include <iostream>
#include <string>
#include <sstream>
#include "System.h"
#include "FileHandler.h"
using namespace std;

static bool inputClosed = false;    // set when the input ends (for example with piped input)

// ---------- Small helpers ----------

static string intToText(int number) {
    stringstream out;
    out << number;
    return out.str();
}

static bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static string trim(const string& text) {
    size_t start = 0;
    while (start < text.size() && isSpace(text[start])) {
        start++;
    }
    size_t end = text.size();
    while (end > start && isSpace(text[end - 1])) {
        end--;
    }
    return text.substr(start, end - start);
}

// Pads with spaces so table columns line up. Text that is too long still gets one space.
static string pad(const string& text, size_t width) {
    string result = text;
    if (result.size() >= width) {
        return result + " ";
    }
    while (result.size() < width) {
        result += ' ';
    }
    return result;
}

// Accepts an optional minus sign and 1 to 9 digits. Nothing else.
static bool parseWholeNumber(const string& text, int& value) {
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

// ---------- Reading input: safe line/integer prompts from stdin ----------

static bool readLine(const string& prompt, string& line) {
    cout << prompt;
    string raw;
    if (!getline(cin, raw)) {
        inputClosed = true;
        line = "";
        return false;
    }
    line = trim(raw);
    return true;
}

static bool readInt(const string& prompt, int& value) {
    string line;
    if (!readLine(prompt, line)) {
        return false;
    }
    if (!parseWholeNumber(line, value)) {
        cout << "That is not a valid whole number. Action cancelled." << endl;
        return false;
    }
    return true;
}

// An empty answer keeps the current value
static bool readTextOrKeep(const string& label, const string& current, string& value) {
    string line;
    if (!readLine(label + " [" + current + "]: ", line)) {
        return false;
    }
    value = line.empty() ? current : line;
    return true;
}

static bool readIntOrKeep(const string& label, int current, int& value) {
    string line;
    if (!readLine(label + " [" + intToText(current) + "]: ", line)) {
        return false;
    }
    if (line.empty()) {
        value = current;
        return true;
    }
    if (!parseWholeNumber(line, value)) {
        cout << "That is not a valid whole number. Action cancelled." << endl;
        return false;
    }
    return true;
}

static bool askYesNo(const string& prompt) {
    string line;
    if (!readLine(prompt, line)) {
        return false;
    }
    return !line.empty() && (line[0] == 'y' || line[0] == 'Y');
}

// ---------- Printing: formatted tables, routes, and case details ----------

static void report(bool ok, const string& message) {
    cout << (ok ? "OK: " : "Error: ") << message << endl;
}

static string nodeLabel(const System& sys, int node) {
    const Graph& graph = sys.getGraph();
    if (!graph.isValidNode(node)) {
        return intToText(node) + " (invalid)";
    }
    return intToText(node) + " " + graph.getNodeInfo(node).name;
}

static string idOrDash(int id) {
    if (id == NO_ID) {
        return "-";
    }
    return intToText(id);
}

static void printRoute(const System& sys, const LinkedList<int>& route) {
    cout << "  ";
    for (ListNode<int>* current = route.getHead(); current != nullptr; current = current->next) {
        if (current != route.getHead()) {
            cout << " -> ";
        }
        cout << nodeLabel(sys, current->data);
    }
    cout << endl;
}

static void printDetails(const System& sys, const Emergency& emergency) {
    cout << "Case " << emergency.id << endl;
    cout << "  Patient:    " << emergency.patientName << endl;
    cout << "  Type:       " << emergency.emergencyType << endl;
    cout << "  Location:   " << nodeLabel(sys, emergency.location) << endl;
    cout << "  Severity:   " << emergency.severity << endl;
    cout << "  Status:     " << statusToString(emergency.status) << endl;
    cout << "  Arrival no: " << emergency.sequence << endl;
    cout << "  Ambulance:  " << (emergency.ambulanceId == NO_ID ? "none" : intToText(emergency.ambulanceId)) << endl;
    cout << "  Hospital:   " << (emergency.hospitalId == NO_ID ? "none" : intToText(emergency.hospitalId)) << endl;
    cout << "  History:    ";
    for (ListNode<StatusEntry>* entry = emergency.history.getHead(); entry != nullptr; entry = entry->next) {
        if (entry != emergency.history.getHead()) {
            cout << " -> ";
        }
        cout << statusToString(entry->data.status) << " (event " << entry->data.eventNumber << ")";
    }
    cout << endl;
}

static void printMenu() {
    cout << endl;
    cout << "========== PulsePath: Emergency Dispatch ==========" << endl;
    cout << " 1. Add emergency" << endl;
    cout << " 2. Search emergency by ID" << endl;
    cout << " 3. Edit waiting emergency" << endl;
    cout << " 4. Cancel waiting emergency" << endl;
    cout << " 5. Dispatch highest-priority emergency" << endl;
    cout << " 6. Mark patient delivered" << endl;
    cout << " 7. Discharge patient" << endl;
    cout << " 8. Show waiting emergencies (priority order)" << endl;
    cout << " 9. Show active emergencies" << endl;
    cout << "10. Show ambulances" << endl;
    cout << "11. Show hospital beds" << endl;
    cout << "12. Search discharged history by ID" << endl;
    cout << "13. Show discharged history (sorted by ID)" << endl;
    cout << "14. Show city map" << endl;
    cout << "15. Save data" << endl;
    cout << "16. Load data" << endl;
    cout << " 0. Exit" << endl;
}

// ---------- Display options: menu commands that inspect system state ----------

static void showWaiting(const System& sys) {
    LinkedList<int> ids;
    sys.getWaitingOrder(ids);
    if (ids.isEmpty()) {
        cout << "There are no waiting emergencies." << endl;
        return;
    }
    cout << "Waiting emergencies (" << ids.size() << "), most urgent first:" << endl;
    cout << pad("Rank", 6) << pad("ID", 7) << pad("Sev", 5) << pad("Arrival", 9)
              << pad("Patient", 14) << pad("Type", 16) << "Location" << endl;
    int rank = 1;
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Emergency* e = sys.findEmergency(current->data);
        if (e == nullptr) {
            continue;
        }
        cout << pad(intToText(rank), 6) << pad(intToText(e->id), 7) << pad(intToText(e->severity), 5)
                  << pad(intToText(e->sequence), 9) << pad(e->patientName, 14) << pad(e->emergencyType, 16)
                  << nodeLabel(sys, e->location) << endl;
        rank++;
    }
}

static void showActive(const System& sys) {
    LinkedList<int> ids;
    sys.getActiveCaseIds(ids);
    if (ids.isEmpty()) {
        cout << "There are no active emergencies." << endl;
        return;
    }
    cout << "Active emergencies (" << ids.size() << "), sorted by ID:" << endl;
    cout << pad("ID", 7) << pad("Patient", 14) << pad("Type", 16) << pad("Location", 20)
              << pad("Sev", 5) << pad("Status", 12) << pad("Amb", 6) << "Hosp" << endl;
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Emergency* e = sys.findEmergency(current->data);
        if (e == nullptr) {
            continue;
        }
        cout << pad(intToText(e->id), 7) << pad(e->patientName, 14) << pad(e->emergencyType, 16)
                  << pad(nodeLabel(sys, e->location), 20) << pad(intToText(e->severity), 5)
                  << pad(statusToString(e->status), 12) << pad(idOrDash(e->ambulanceId), 6)
                  << idOrDash(e->hospitalId) << endl;
    }
}

static void showAmbulances(const System& sys) {
    LinkedList<int> ids;
    sys.getAmbulanceIds(ids);
    if (ids.isEmpty()) {
        cout << "There are no ambulances." << endl;
        return;
    }
    cout << "Ambulances:" << endl;
    cout << pad("ID", 6) << pad("Location", 24) << "Status" << endl;
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Ambulance* a = sys.findAmbulance(current->data);
        if (a == nullptr) {
            continue;
        }
        cout << pad(intToText(a->id), 6) << pad(nodeLabel(sys, a->location), 24)
                  << (a->isFree ? "Free" : "Busy") << endl;
    }
}

static void showHospitals(const System& sys) {
    LinkedList<int> ids;
    sys.getHospitalIds(ids);
    if (ids.isEmpty()) {
        cout << "There are no hospitals." << endl;
        return;
    }
    cout << "Hospitals:" << endl;
    cout << pad("ID", 6) << pad("Location", 24) << pad("Total", 7) << pad("Free", 7) << "Occupied" << endl;
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Hospital* h = sys.findHospital(current->data);
        if (h == nullptr) {
            continue;
        }
        cout << pad(intToText(h->id), 6) << pad(nodeLabel(sys, h->location), 24)
                  << pad(intToText(h->totalBeds), 7) << pad(intToText(h->availableBeds), 7)
                  << (h->totalBeds - h->availableBeds) << endl;
    }
}

static void showHistory(const System& sys) {
    LinkedList<int> ids;
    sys.getDischargedIds(ids);
    if (ids.isEmpty()) {
        cout << "The discharged history is empty." << endl;
        return;
    }
    cout << "Discharged history (" << ids.size() << "), sorted by ID:" << endl;
    cout << pad("ID", 7) << pad("Patient", 14) << pad("Type", 16) << pad("Sev", 5)
              << pad("Amb", 6) << "Hosp" << endl;
    for (ListNode<int>* current = ids.getHead(); current != nullptr; current = current->next) {
        const Emergency* e = sys.findEmergency(current->data);
        if (e == nullptr) {
            continue;
        }
        cout << pad(intToText(e->id), 7) << pad(e->patientName, 14) << pad(e->emergencyType, 16)
                  << pad(intToText(e->severity), 5) << pad(idOrDash(e->ambulanceId), 6)
                  << idOrDash(e->hospitalId) << endl;
    }
}

static void showMap(const System& sys) {
    const Graph& graph = sys.getGraph();
    cout << "City map: " << graph.getNodeCount() << " nodes, " << graph.countRoads()
              << " roads. Each road is shown as neighbour(length)." << endl;
    for (int i = 0; i < graph.getNodeCount(); i++) {
        cout << pad(intToText(i), 4) << pad(graph.getNodeInfo(i).name, 18) << "roads: ";
        for (ListNode<Road>* current = graph.getRoadsFrom(i).getHead(); current != nullptr; current = current->next) {
            cout << current->data.to << "(" << current->data.length << ") ";
        }
        cout << endl;
    }
}

// ---------- Action options: menu commands that mutate cases or save data ----------

static void addAction(System& sys) {
    int id = 0;
    int node = 0;
    int severity = 0;
    string name;
    string type;
    string message;
    int lastNode = sys.getGraph().getNodeCount() - 1;

    cout << "Assigned Case ID: " << sys.getNextAutoCaseId() << endl;
    if (!readLine("Patient name (one word, use _ for spaces): ", name)) return;
    if (!readLine("Emergency type (one word, use _ for spaces): ", type)) return;
    if (!readInt("Patient location (node 0 to " + intToText(lastNode) + "): ", node)) return;
    if (!readInt("Severity (1 = minor ... 5 = critical): ", severity)) return;

    bool ok = sys.addAutoEmergency(name, type, node, severity, id, message);
    report(ok, message);
}

static void searchAction(const System& sys) {
    int id = 0;
    if (!readInt("Case ID to search for: ", id)) return;
    const Emergency* emergency = sys.findEmergency(id);
    if (emergency == nullptr) {
        cout << "No case with ID " << id << " exists." << endl;
        return;
    }
    printDetails(sys, *emergency);
}

static void editAction(System& sys) {
    int id = 0;
    if (!readInt("Case ID to edit: ", id)) return;
    const Emergency* current = sys.findEmergency(id);
    if (current == nullptr) {
        cout << "Error: Case " << id << " was not found." << endl;
        return;
    }
    if (current->status != WAITING) {
        cout << "Error: Case " << id << " is " << statusToString(current->status)
                  << ", so it can no longer be edited. Only Waiting cases can be edited." << endl;
        return;
    }

    // Copy the current values first, then ask for new ones (empty answer = keep)
    string oldName = current->patientName;
    string oldType = current->emergencyType;
    int oldNode = current->location;
    int oldSeverity = current->severity;
    string newName;
    string newType;
    int newNode = 0;
    int newSeverity = 0;
    string message;

    cout << "Press Enter to keep the value shown in [brackets]." << endl;
    if (!readTextOrKeep("Patient name", oldName, newName)) return;
    if (!readTextOrKeep("Emergency type", oldType, newType)) return;
    if (!readIntOrKeep("Location node", oldNode, newNode)) return;
    if (!readIntOrKeep("Severity (1-5)", oldSeverity, newSeverity)) return;

    bool ok = sys.editWaitingCase(id, newName, newType, newNode, newSeverity, message);
    report(ok, message);
}

static void cancelAction(System& sys) {
    int id = 0;
    string message;
    if (!readInt("Case ID to cancel: ", id)) return;
    bool ok = sys.cancelWaitingCase(id, message);
    report(ok, message);
}

static void dispatchAction(System& sys) {
    DispatchInfo info;
    string message;
    if (!sys.dispatchNext(info, message)) {
        cout << "Not dispatched: " << message << endl;
        return;
    }
    cout << "OK: " << message << endl;
    cout << "Route to the patient (distance " << info.ambulanceDistance << "):" << endl;
    printRoute(sys, info.routeToPatient);
    cout << "Route to the hospital (distance " << info.hospitalDistance << "):" << endl;
    printRoute(sys, info.routeToHospital);
    cout << "Total distance: " << (info.ambulanceDistance + info.hospitalDistance) << endl;
}

static void deliveredAction(System& sys) {
    int id = 0;
    string message;
    if (!readInt("Case ID that was delivered: ", id)) return;
    bool ok = sys.markDelivered(id, message);
    report(ok, message);
}

static void dischargeAction(System& sys) {
    int id = 0;
    string message;
    if (!readInt("Case ID to discharge: ", id)) return;
    bool ok = sys.dischargePatient(id, message);
    report(ok, message);
}

static void historySearchAction(const System& sys) {
    int id = 0;
    if (!readInt("Case ID to look up in the history: ", id)) return;
    const Emergency* emergency = sys.findEmergency(id);
    if (emergency == nullptr) {
        cout << "No case with ID " << id << " exists." << endl;
        return;
    }
    if (emergency->status != DISCHARGED) {
        cout << "Case " << id << " is not in the discharged history. It is currently "
                  << statusToString(emergency->status) << "." << endl;
        return;
    }
    printDetails(sys, *emergency);
}

static void saveAction(const System& sys, const string& folder) {
    string message;
    bool ok = saveSystem(sys, folder, message);
    report(ok, message);
}

static void loadAction(System*& sys, const string& folder) {
    cout << "Loading replaces everything now in memory. Unsaved changes will be lost." << endl;
    if (!askYesNo("Continue? (y/n): ")) {
        cout << "Load cancelled." << endl;
        return;
    }
    string message;
    System* fresh = loadSystem(folder, message);
    if (fresh == nullptr) {
        cout << "Error: " << message << endl;
        cout << "The current data was kept." << endl;
        return;
    }
    delete sys;
    sys = fresh;
    cout << "OK: " << message << endl;
}

// ---------- Main: startup data load & interactive command loop ----------

int main(int argc, char* argv[]) {
    string folder = "data";
    if (argc > 1) {
        folder = argv[1];
    }

    string message;
    System* sys = loadSystem(folder, message);
    if (sys == nullptr) {
        cout << "PulsePath could not start: " << message << endl;
        return 1;
    }
    cout << message << endl;

    bool running = true;
    while (running && !inputClosed) {
        printMenu();
        int choice = -1;
        if (!readInt("Choose an option: ", choice)) {
            continue;
        }
        cout << endl;

        switch (choice) {
            case 1:  addAction(*sys); break;
            case 2:  searchAction(*sys); break;
            case 3:  editAction(*sys); break;
            case 4:  cancelAction(*sys); break;
            case 5:  dispatchAction(*sys); break;
            case 6:  deliveredAction(*sys); break;
            case 7:  dischargeAction(*sys); break;
            case 8:  showWaiting(*sys); break;
            case 9:  showActive(*sys); break;
            case 10: showAmbulances(*sys); break;
            case 11: showHospitals(*sys); break;
            case 12: historySearchAction(*sys); break;
            case 13: showHistory(*sys); break;
            case 14: showMap(*sys); break;
            case 15: saveAction(*sys, folder); break;
            case 16: loadAction(sys, folder); break;
            case 0:
                if (askYesNo("Save before exiting? (y/n): ")) {
                    saveAction(*sys, folder);
                }
                running = false;
                break;
            default:
                cout << "Please choose a number from 0 to 16." << endl;
                break;
        }
    }

    delete sys;
    return 0;
}