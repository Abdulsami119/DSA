// ---------- System core: initialization & small validation helpers ----------

#include "System.h"
#include <ctime>
#include <sstream>
using namespace std;

static string numberToText(int number) {
    stringstream out;
    out << number;
    return out.str();
}

// True if the text is not empty and has no spaces, tabs or line breaks
static bool isSingleWord(const string& text) {
    if (text.empty()) {
        return false;
    }
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            return false;
        }
    }
    return true;
}

System::System() : nextSequence(1), nextCaseId(1), eventCounter(0) {}

Graph& System::getGraph() {
    return graph;
}

const Graph& System::getGraph() const {
    return graph;
}

// ---------- Ambulances and hospitals: register and look up resources ----------

bool System::addAmbulance(int id, int location, bool isFree) {
    if (id <= 0 || !graph.isValidNode(location) || ambulances.contains(id)) {
        return false;
    }
    Ambulance ambulance(id, location);
    ambulance.isFree = isFree;
    return ambulances.insert(id, ambulance);
}

bool System::addHospital(int id, int location, int totalBeds, int availableBeds) {
    if (id <= 0 || !graph.isValidNode(location) || hospitals.contains(id)) {
        return false;
    }
    if (totalBeds <= 0 || availableBeds < 0 || availableBeds > totalBeds) {
        return false;
    }
    return hospitals.insert(id, Hospital(id, location, totalBeds, availableBeds));
}

const Ambulance* System::findAmbulance(int id) const {
    return ambulances.find(id);
}

const Hospital* System::findHospital(int id) const {
    return hospitals.find(id);
}

// ---------- Emergencies: add, edit, cancel, and validate active cases ----------

bool System::validateCaseDetails(const string& name, const string& type,
                                 int node, int severity, string& message) const {
    if (!isSingleWord(name)) {
        message = "Patient name must be one word with no spaces (use _ instead).";
        return false;
    }
    if (!isSingleWord(type)) {
        message = "Emergency type must be one word with no spaces (use _ instead).";
        return false;
    }
    if (!graph.isValidNode(node)) {
        message = "Location is not a valid node on the map.";
        return false;
    }
    if (severity < 1 || severity > 5) {
        message = "Severity must be between 1 and 5.";
        return false;
    }
    return true;
}

int System::findWaitingIndex(int caseId) const {
    for (int i = 0; i < waiting.size(); i++) {
        if (waiting.at(i).caseId == caseId) {
            return i;
        }
    }
    return -1;
}

bool System::addEmergency(int id, const string& name, const string& type,
                          int node, int severity, string& message) {
    if (id <= 0) {
        message = "Case ID must be a positive number.";
        return false;
    }
    if (activeCases.contains(id) || history.contains(id)) {
        message = "Case ID " + numberToText(id) + " already exists.";
        return false;
    }
    if (!validateCaseDetails(name, type, node, severity, message)) {
        return false;
    }

    // Everything is valid, so from here on the case is really added
    Emergency emergency(id, name, type, node, severity, nextSequence);
    nextSequence++;
    if (id >= nextCaseId) {
        nextCaseId = id + 1;
    }
    eventCounter++;
    emergency.changeStatus(WAITING, eventCounter);

    activeCases.insert(id, emergency);
    waiting.insert(WaitingEntry(id, severity, emergency.sequence));

    message = "Case " + numberToText(id) + " added to the waiting list.";
    return true;
}

bool System::addAutoEmergency(const string& name, const string& type,
                              int node, int severity, int& assignedId, string& message) {
    int id = nextCaseId;
    while (activeCases.contains(id) || history.contains(id)) {
        id++;
    }
    if (!addEmergency(id, name, type, node, severity, message)) {
        return false;
    }
    assignedId = id;
    return true;
}

int System::getNextAutoCaseId() const {
    return nextCaseId;
}

const Emergency* System::findEmergency(int id) const {
    const Emergency* active = activeCases.find(id);
    if (active != nullptr) {
        return active;
    }
    return history.find(id);
}

bool System::editWaitingCase(int id, const string& newName, const string& newType,
                             int newNode, int newSeverity, string& message) {
    Emergency* emergency = activeCases.find(id);
    if (emergency == nullptr) {
        message = "Case " + numberToText(id) + " was not found among active cases.";
        return false;
    }
    if (emergency->status != WAITING) {
        message = "Case " + numberToText(id) + " is " + statusToString(emergency->status)
                  + ", so it can no longer be edited.";
        return false;
    }
    if (!validateCaseDetails(newName, newType, newNode, newSeverity, message)) {
        return false;
    }
    int index = findWaitingIndex(id);
    if (index == -1) {
        message = "Internal error: waiting case " + numberToText(id) + " is missing from the heap.";
        return false;
    }

    emergency->patientName = newName;
    emergency->emergencyType = newType;
    emergency->location = newNode;
    if (emergency->severity != newSeverity) {
        emergency->severity = newSeverity;
        // The arrival number stays the same, so the case keeps its place among equals
        waiting.replaceAt(index, WaitingEntry(id, newSeverity, emergency->sequence));
    }

    message = "Case " + numberToText(id) + " updated.";
    return true;
}

bool System::cancelWaitingCase(int id, string& message) {
    Emergency* emergency = activeCases.find(id);
    if (emergency == nullptr) {
        message = "Case " + numberToText(id) + " was not found among active cases.";
        return false;
    }
    if (emergency->status != WAITING) {
        message = "Case " + numberToText(id) + " is " + statusToString(emergency->status)
                  + ", so it can no longer be cancelled.";
        return false;
    }
    int index = findWaitingIndex(id);
    if (index == -1) {
        message = "Internal error: waiting case " + numberToText(id) + " is missing from the heap.";
        return false;
    }

    waiting.removeAt(index);
    activeCases.remove(id);     // the emergency pointer is not valid after this line

    message = "Case " + numberToText(id) + " cancelled.";
    return true;
}

void System::getWaitingOrder(LinkedList<int>& caseIds) const {
    caseIds.clear();
    Heap<WaitingEntry> copy(waiting);    // pop the copy, so the real heap stays unchanged
    WaitingEntry entry;
    while (copy.removeTop(entry)) {
        caseIds.insertAtTail(entry.caseId);
    }
}

int System::getWaitingCount() const {
    return waiting.size();
}

int System::getActiveCount() const {
    return activeCases.size();
}
// ---------- Dispatch: pick highest-priority case + nearest ambulance & hospital ----------

int System::chooseNearestAmbulance(const ShortestPaths& paths, bool& anyFree) const {
    anyFree = false;
    int bestId = NO_ID;
    int bestDistance = -1;
    for (int i = 0; i < ambulances.bucketCount(); i++) {
        for (ListNode< HashEntry<Ambulance> >* current = ambulances.bucketAt(i).getHead();
             current != nullptr; current = current->next) {
            const Ambulance& ambulance = current->data.value;
            if (!ambulance.isFree) {
                continue;
            }
            anyFree = true;
            int distance = paths.getDistance(ambulance.location);
            if (distance < 0) {
                continue;       // unreachable because of closed roads
            }
            if (bestId == NO_ID || distance < bestDistance
                || (distance == bestDistance && ambulance.id < bestId)) {
                bestId = ambulance.id;
                bestDistance = distance;
            }
        }
    }
    return bestId;
}

int System::chooseNearestHospital(const ShortestPaths& paths, bool& anyFreeBed) const {
    anyFreeBed = false;
    int bestId = NO_ID;
    int bestDistance = -1;
    for (int i = 0; i < hospitals.bucketCount(); i++) {
        for (ListNode< HashEntry<Hospital> >* current = hospitals.bucketAt(i).getHead();
             current != nullptr; current = current->next) {
            const Hospital& hospital = current->data.value;
            if (!hospital.hasFreeBed()) {
                continue;
            }
            anyFreeBed = true;
            int distance = paths.getDistance(hospital.location);
            if (distance < 0) {
                continue;       // unreachable because of closed roads
            }
            if (bestId == NO_ID || distance < bestDistance
                || (distance == bestDistance && hospital.id < bestId)) {
                bestId = hospital.id;
                bestDistance = distance;
            }
        }
    }
    return bestId;
}

bool System::getRecommendedDispatch(DispatchInfo& info, string& message) const {
    info = DispatchInfo();

    // Look at the highest-priority case without removing it.
    if (waiting.isEmpty()) {
        message = "There are no waiting emergencies to dispatch.";
        return false;
    }
    WaitingEntry top = waiting.peek();
    const Emergency* emergency = activeCases.find(top.caseId);
    if (emergency == nullptr) {
        message = "Internal error: waiting case " + numberToText(top.caseId)
                  + " is missing from the active cases.";
        return false;
    }

    // Use the same Dijkstra search and resource selection as dispatchNext.
    ShortestPaths paths;
    graph.findShortestPaths(emergency->location, paths);

    // Steps 5-6: nearest free ambulance and nearest hospital with a free bed
    bool anyFreeAmbulance = false;
    bool anyFreeBed = false;
    int ambulanceId = chooseNearestAmbulance(paths, anyFreeAmbulance);
    int hospitalId = chooseNearestHospital(paths, anyFreeBed);

    if (ambulanceId == NO_ID || hospitalId == NO_ID) {
        string problems = "";
        if (!anyFreeAmbulance) {
            problems += " No ambulance is free.";
        } else if (ambulanceId == NO_ID) {
            problems += " No free ambulance can reach the patient.";
        }
        if (!anyFreeBed) {
            problems += " No hospital has a free bed.";
        } else if (hospitalId == NO_ID) {
            problems += " No hospital with a free bed can be reached from the patient.";
        }
        message = "Case " + numberToText(top.caseId) + " cannot be dispatched." + problems;
        return false;
    }

    const Ambulance* ambulance = ambulances.find(ambulanceId);
    const Hospital* hospital = hospitals.find(hospitalId);
    if (ambulance == nullptr || hospital == nullptr) {
        message = "Internal error: a recommended ambulance or hospital does not exist.";
        return false;
    }

    info.caseId = top.caseId;
    info.ambulanceId = ambulanceId;
    info.hospitalId = hospitalId;
    info.ambulanceDistance = paths.getDistance(ambulance->location);
    info.hospitalDistance = paths.getDistance(hospital->location);

    // getPath gives patient -> ambulance, so insert at the head to reverse it
    LinkedList<int> fromPatient;
    paths.getPath(ambulance->location, fromPatient);
    for (ListNode<int>* current = fromPatient.getHead(); current != nullptr; current = current->next) {
        info.routeToPatient.insertAtHead(current->data);
    }
    paths.getPath(hospital->location, info.routeToHospital);

    message = "Recommended routes calculated for case " + numberToText(top.caseId) + ".";
    return true;
}

bool System::dispatchNext(DispatchInfo& info, string& message) {
    if (!getRecommendedDispatch(info, message)) {
        return false;
    }

    Emergency* emergency = activeCases.find(info.caseId);
    Ambulance* ambulance = ambulances.find(info.ambulanceId);
    Hospital* hospital = hospitals.find(info.hospitalId);
    if (emergency == nullptr || ambulance == nullptr || hospital == nullptr || waiting.isEmpty()
        || waiting.peek().caseId != info.caseId) {
        info = DispatchInfo();
        message = "Internal error: the recommended dispatch resources changed before dispatch.";
        return false;
    }

    WaitingEntry removed;
    waiting.removeTop(removed);
    ambulance->isFree = false;
    hospital->availableBeds--;
    emergency->ambulanceId = info.ambulanceId;
    emergency->hospitalId = info.hospitalId;
    eventCounter++;
    emergency->changeStatus(DISPATCHED, eventCounter);

    message = "Case " + numberToText(info.caseId) + " dispatched: ambulance "
              + numberToText(info.ambulanceId) + " (distance " + numberToText(info.ambulanceDistance)
              + ") goes to the patient, then to hospital " + numberToText(info.hospitalId)
              + " (distance " + numberToText(info.hospitalDistance) + ").";
    return true;
}
// ---------- Delivered and Discharged: advance case lifecycle & free resources ----------

Emergency* System::findActiveCaseOrExplain(int id, string& message) {
    Emergency* emergency = activeCases.find(id);
    if (emergency != nullptr) {
        return emergency;
    }
    if (history.contains(id)) {
        message = "Case " + numberToText(id) + " is already Discharged.";
    } else {
        message = "Case " + numberToText(id) + " was not found.";
    }
    return nullptr;
}

bool System::markDelivered(int id, string& message) {
    Emergency* emergency = findActiveCaseOrExplain(id, message);
    if (emergency == nullptr) {
        return false;
    }
    if (emergency->status != DISPATCHED) {
        message = "Case " + numberToText(id) + " is " + statusToString(emergency->status)
                  + ", so it cannot be marked delivered. Only a Dispatched case can be.";
        return false;
    }
    Ambulance* ambulance = ambulances.find(emergency->ambulanceId);
    Hospital* hospital = hospitals.find(emergency->hospitalId);
    if (ambulance == nullptr || hospital == nullptr) {
        message = "Internal error: case " + numberToText(id)
                  + " has an ambulance or hospital that does not exist.";
        return false;
    }

    time_t deliveredAt = time(nullptr);
    if (deliveredAt == static_cast<time_t>(-1)) {
        message = "Could not record the hospital arrival timestamp for case " + numberToText(id) + ".";
        return false;
    }

    // All checks passed, so make the changes
    eventCounter++;
    emergency->changeStatus(DELIVERED, eventCounter);
    emergency->deliveredAt = static_cast<long long>(deliveredAt);
    ambulance->isFree = true;
    ambulance->location = hospital->location;

    message = "Case " + numberToText(id) + " delivered to hospital " + numberToText(hospital->id)
              + ". Ambulance " + numberToText(ambulance->id) + " is free at node "
              + numberToText(hospital->location) + ".";
    return true;
}

bool System::dischargePatient(int id, string& message) {
    Emergency* emergency = findActiveCaseOrExplain(id, message);
    if (emergency == nullptr) {
        return false;
    }
    if (emergency->status != DELIVERED) {
        message = "Case " + numberToText(id) + " is " + statusToString(emergency->status)
                  + ", so it cannot be discharged. Only a Delivered case can be.";
        return false;
    }
    Hospital* hospital = hospitals.find(emergency->hospitalId);
    if (hospital == nullptr) {
        message = "Internal error: case " + numberToText(id) + " has a hospital that does not exist.";
        return false;
    }

    // All checks passed, so make the changes
    eventCounter++;
    emergency->changeStatus(DISCHARGED, eventCounter);
    hospital->availableBeds++;

    Emergency finished = *emergency;     // copy first: the pointer is not valid after remove
    activeCases.remove(id);
    history.insert(id, finished);

    message = "Case " + numberToText(id) + " discharged. A bed is free again at hospital "
              + numberToText(hospital->id) + ".";
    return true;
}

// ---------- Sorted ID lists: snapshot ordered IDs for UI/tables/saving ----------

// Writes every key it is given to the end of a list
template <typename T>
struct IdCollector {
    LinkedList<int>* list;

    void operator()(int key, const T&) const {
        list->insertAtTail(key);
    }
};

// A hash table has no order, so the keys go through a temporary AVL tree to come out sorted
template <typename T>
static void collectSortedIds(const HashTable<T>& table, LinkedList<int>& ids) {
    ids.clear();
    AVLTree<int> sorter;
    for (int i = 0; i < table.bucketCount(); i++) {
        for (ListNode< HashEntry<T> >* current = table.bucketAt(i).getHead();
             current != nullptr; current = current->next) {
            sorter.insert(current->data.key, 0);
        }
    }
    IdCollector<int> collector;
    collector.list = &ids;
    sorter.inOrder(collector);
}

void System::getActiveCaseIds(LinkedList<int>& ids) const {
    collectSortedIds(activeCases, ids);
}

void System::getAmbulanceIds(LinkedList<int>& ids) const {
    collectSortedIds(ambulances, ids);
}

void System::getHospitalIds(LinkedList<int>& ids) const {
    collectSortedIds(hospitals, ids);
}

void System::getDischargedIds(LinkedList<int>& ids) const {
    ids.clear();
    IdCollector<Emergency> collector;
    collector.list = &ids;
    history.inOrder(collector);
}

int System::getDischargedCount() const {
    return history.size();
}

int System::getAmbulanceCount() const {
    return ambulances.size();
}

int System::getHospitalCount() const {
    return hospitals.size();
}

// ---------- Restoring saved cases: reload persisted cases without re-allocating resources ----------

bool System::restoreCase(const Emergency& emergency) {
    if (activeCases.contains(emergency.id) || history.contains(emergency.id)) {
        return false;
    }
    if (emergency.status == DISCHARGED) {
        history.insert(emergency.id, emergency);
    } else {
        activeCases.insert(emergency.id, emergency);
        if (emergency.status == WAITING) {
            waiting.insert(WaitingEntry(emergency.id, emergency.severity, emergency.sequence));
        }
    }
    if (emergency.id >= nextCaseId) {
        nextCaseId = emergency.id + 1;
    }
    return true;
}

void System::setCounters(int newNextSequence, int newEventCounter) {
    nextSequence = newNextSequence;
    eventCounter = newEventCounter;
}

int System::getNextSequence() const {
    return nextSequence;
}

int System::getEventCounter() const {
    return eventCounter;
}
