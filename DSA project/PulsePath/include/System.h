// Core PulsePath engine: coordinates map graph, priority queue, resources, and case lifecycle.
#ifndef SYSTEM_H
#define SYSTEM_H

#include <string>
using namespace std;

#include "Graph.h"
#include "Heap.h"
#include "HashTable.h"
#include "AVLTree.h"
#include "LinkedList.h"
#include "Emergency.h"
#include "Ambulance.h"
#include "Hospital.h"

// The result of a successful dispatch
struct DispatchInfo {
    int caseId;
    int ambulanceId;
    int hospitalId;
    int ambulanceDistance;           // ambulance's location to the patient
    int hospitalDistance;            // patient to the hospital
    LinkedList<int> routeToPatient;  // map nodes, from the ambulance's location to the patient
    LinkedList<int> routeToHospital; // map nodes, from the patient to the hospital

    DispatchInfo()
        : caseId(NO_ID), ambulanceId(NO_ID), hospitalId(NO_ID),
          ambulanceDistance(-1), hospitalDistance(-1) {}
};

class System {
private:
    Graph graph;
    Heap<WaitingEntry> waiting;          // the waiting list: the heap itself
    HashTable<Emergency> activeCases;    // Waiting, Dispatched and Delivered cases
    HashTable<Ambulance> ambulances;
    HashTable<Hospital> hospitals;
    AVLTree<Emergency> history;          // Discharged cases, sorted by ID
    int nextSequence;                    // arrival number for the next new case
    int nextCaseId;                      // auto-assigned ID for the next arriving case
    int eventCounter;                    // counts status changes

    // Checks name, type, location and severity. Fills message if something is wrong.
    bool validateCaseDetails(const string& name, const string& type,
                             int node, int severity, string& message) const;

    // Position of a case inside the heap array, or -1. O(n)
    int findWaitingIndex(int caseId) const;

    // Nearest free, reachable ambulance (smaller ID on a tie), or NO_ID.
    // anyFree tells whether at least one ambulance is free at all.
    int chooseNearestAmbulance(const ShortestPaths& paths, bool& anyFree) const;

    // Nearest reachable hospital with a free bed (smaller ID on a tie), or NO_ID.
    // anyFreeBed tells whether at least one hospital has a free bed at all.
    int chooseNearestHospital(const ShortestPaths& paths, bool& anyFreeBed) const;

    // Finds an active case for a status change. If there is none, returns nullptr
    // and message says whether the case is already discharged or does not exist.
    Emergency* findActiveCaseOrExplain(int id, string& message);

public:
    System();


    Graph& getGraph();
    const Graph& getGraph() const;

    // Setup. Return false for a bad ID, bad node, duplicate ID or bad bed numbers.
    bool addAmbulance(int id, int location, bool isFree = true);
    bool addHospital(int id, int location, int totalBeds, int availableBeds);
    const Ambulance* findAmbulance(int id) const;
    const Hospital* findHospital(int id) const;

    // Emergencies. On failure nothing is changed and message says why.
    bool addEmergency(int id, const string& name, const string& type,
                      int node, int severity, string& message);
    bool addAutoEmergency(const string& name, const string& type,
                          int node, int severity, int& assignedId, string& message);
    int getNextAutoCaseId() const;
    bool editWaitingCase(int id, const string& newName, const string& newType,
                         int newNode, int newSeverity, string& message);
    bool cancelWaitingCase(int id, string& message);

    // Dispatches the highest-priority waiting case. If it cannot be dispatched,
    // returns false and changes nothing. On success info holds the routes.
    bool dispatchNext(DispatchInfo& info, string& message);

    // Calculates the same assignment and routes as dispatchNext without changing state.
    bool getRecommendedDispatch(DispatchInfo& info, string& message) const;

    // Dispatched -> Delivered. Frees the ambulance and moves it to the hospital's node.
    bool markDelivered(int id, string& message);

    // Delivered -> Discharged. Frees the bed and moves the case into the history tree.
    bool dischargePatient(int id, string& message);

    // Looks in active cases first, then in the discharged history
    const Emergency* findEmergency(int id) const;

    // Fills caseIds with the waiting cases, highest priority first. Does not change the heap.
    void getWaitingOrder(LinkedList<int>& caseIds) const;

    // These fill the list with IDs in ascending order (the old list contents are removed)
    void getActiveCaseIds(LinkedList<int>& ids) const;
    void getAmbulanceIds(LinkedList<int>& ids) const;
    void getHospitalIds(LinkedList<int>& ids) const;
    void getDischargedIds(LinkedList<int>& ids) const;

    int getWaitingCount() const;
    int getActiveCount() const;
    int getDischargedCount() const;
    int getAmbulanceCount() const;
    int getHospitalCount() const;

    
    // For loading saved data. The caller must already have checked the case.
    // Returns false if the ID is already used. Does not change ambulances or hospitals.
    bool restoreCase(const Emergency& emergency);
    void setCounters(int newNextSequence, int newEventCounter);
    int getNextSequence() const;
    int getEventCounter() const;
};

#endif