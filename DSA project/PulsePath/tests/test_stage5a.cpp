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

std::string waitingOrderToString(const System& sys) {
    LinkedList<int> order;
    sys.getWaitingOrder(order);
    std::stringstream out;
    for (ListNode<int>* current = order.getHead(); current != nullptr; current = current->next) {
        if (current != order.getHead()) {
            out << " ";
        }
        out << current->data;
    }
    return out.str();
}

// Checks every neighbouring pair: higher severity first, or earlier arrival if equal
bool orderIsCorrect(const System& sys) {
    LinkedList<int> order;
    sys.getWaitingOrder(order);
    if (order.size() != sys.getWaitingCount()) {
        return false;
    }
    ListNode<int>* current = order.getHead();
    while (current != nullptr && current->next != nullptr) {
        const Emergency* a = sys.findEmergency(current->data);
        const Emergency* b = sys.findEmergency(current->next->data);
        if (a == nullptr || b == nullptr) {
            return false;
        }
        if (a->severity < b->severity) {
            return false;
        }
        if (a->severity == b->severity && a->sequence > b->sequence) {
            return false;
        }
        current = current->next;
    }
    return true;
}

void testSetup(System& sys) {
    std::cout << "--- Setup ---" << std::endl;
    sys.getGraph().reset(6);    // nodes 0 to 5

    check(sys.addAmbulance(1, 0) && sys.addAmbulance(2, 4) && sys.findAmbulance(1)->location == 0
          && sys.findAmbulance(2)->isFree, "ambulances added and found");
    check(!sys.addAmbulance(1, 3) && !sys.addAmbulance(0, 3) && !sys.addAmbulance(5, 6)
          && !sys.addAmbulance(5, -1), "duplicate ID, bad ID and bad node rejected for ambulances");
    check(sys.addHospital(1, 3, 10, 4) && sys.findHospital(1)->totalBeds == 10
          && sys.findHospital(1)->availableBeds == 4, "hospital added with 4 of 10 beds free");
    check(!sys.addHospital(1, 2, 5, 5) && !sys.addHospital(2, 9, 5, 5) && !sys.addHospital(3, 2, 5, 6)
          && !sys.addHospital(4, 2, 0, 0) && !sys.addHospital(5, 2, 5, -1) && !sys.addHospital(-1, 2, 5, 5),
          "duplicate ID, bad node, bad bed numbers and bad ID rejected for hospitals");
    check(sys.findAmbulance(99) == nullptr && sys.findHospital(99) == nullptr
          && sys.getWaitingCount() == 0 && sys.getActiveCount() == 0,
          "missing IDs are not found and there are no cases yet");
}

void testAdding(System& sys) {
    std::cout << "--- Adding emergencies ---" << std::endl;
    std::string message;

    check(sys.addEmergency(101, "Ali", "Cardiac", 2, 3, message) && contains(message, "101"),
          "valid case added");
    const Emergency* first = sys.findEmergency(101);
    check(first != nullptr && first->patientName == "Ali" && first->emergencyType == "Cardiac"
          && first->location == 2 && first->severity == 3 && first->status == WAITING
          && first->ambulanceId == NO_ID && first->hospitalId == NO_ID && first->sequence == 1,
          "new case is stored with the correct fields");
    check(first != nullptr && first->history.size() == 1
          && first->history.getHead()->data.status == WAITING,
          "status history starts with Waiting");

    sys.addEmergency(102, "Sara", "Accident", 1, 5, message);
    sys.addEmergency(103, "Omar", "Stroke", 4, 3, message);
    sys.addEmergency(104, "Hina", "Accident", 5, 5, message);
    sys.addEmergency(105, "Zaid", "Fever", 0, 1, message);
    check(sys.getWaitingCount() == 5 && sys.getActiveCount() == 5, "five cases are waiting and active");
    check(waitingOrderToString(sys) == "102 104 101 103 105",
          "waiting order: severity first, then arrival order");
    check(sys.getWaitingCount() == 5, "listing the waiting order does not remove any case");

    bool duplicate = sys.addEmergency(101, "Other", "Fire", 1, 5, message);
    check(!duplicate && contains(message, "already exists") && sys.findEmergency(101)->patientName == "Ali"
          && sys.getWaitingCount() == 5, "duplicate case ID rejected, original unchanged");
    check(!sys.addEmergency(0, "A", "B", 1, 3, message) && !sys.addEmergency(-5, "A", "B", 1, 3, message),
          "zero and negative IDs rejected");
    check(!sys.addEmergency(110, "A", "B", 1, 0, message) && contains(message, "between 1 and 5")
          && !sys.addEmergency(111, "A", "B", 1, 6, message), "severity 0 and 6 rejected");
    check(!sys.addEmergency(112, "A", "B", 6, 3, message) && contains(message, "node")
          && !sys.addEmergency(113, "A", "B", -1, 3, message), "invalid map nodes rejected");
    check(!sys.addEmergency(114, "", "B", 1, 3, message) && !sys.addEmergency(115, "Ali Khan", "B", 1, 3, message)
          && !sys.addEmergency(116, "A", "", 1, 3, message) && !sys.addEmergency(117, "A", "Heart attack", 1, 3, message),
          "empty names and names with spaces rejected");
    check(sys.getWaitingCount() == 5 && sys.getActiveCount() == 5 && sys.findEmergency(110) == nullptr,
          "rejected cases were not stored");

    check(sys.addEmergency(106, "Zara", "Fever", 1, 2, message) && sys.findEmergency(106)->sequence == 6,
          "rejected cases do not use up arrival numbers (next case gets sequence 6)");
    check(sys.findEmergency(103) != nullptr && sys.findEmergency(103)->patientName == "Omar"
          && sys.findEmergency(999) == nullptr, "search finds an existing case and not a missing one");
}

void testEditing(System& sys) {
    std::cout << "--- Editing ---" << std::endl;
    std::string message;
    // Now waiting (severity, arrival): 101 (3,1)  102 (5,2)  103 (3,3)  104 (5,4)  105 (1,5)  106 (2,6)

    check(sys.editWaitingCase(105, "Zaid", "Fever", 0, 5, message)
          && waitingOrderToString(sys) == "102 104 105 101 103 106",
          "raising severity moves a case up, after earlier cases of the same severity");
    check(sys.editWaitingCase(102, "Sara", "Accident", 1, 1, message)
          && waitingOrderToString(sys) == "104 105 101 103 106 102",
          "lowering severity moves a case down");

    sys.editWaitingCase(103, "Bilal", "Burn", 4, 3, message);
    const Emergency* edited = sys.findEmergency(103);
    check(edited != nullptr && edited->patientName == "Bilal" && edited->emergencyType == "Burn"
          && edited->location == 4 && edited->severity == 3 && edited->history.size() == 1
          && waitingOrderToString(sys) == "104 105 101 103 106 102",
          "editing name, type and location changes the case but not the order");

    check(sys.editWaitingCase(106, "Zara", "Fever", 1, 4, message)
          && waitingOrderToString(sys) == "104 105 106 101 103 102",
          "severity 4 goes after the severity 5 cases");
    check(sys.editWaitingCase(102, "Sara", "Accident", 1, 3, message)
          && waitingOrderToString(sys) == "104 105 106 101 102 103",
          "a case moved to an equal severity keeps its original arrival place");

    check(!sys.editWaitingCase(999, "A", "B", 1, 3, message) && contains(message, "not found"),
          "editing a missing case is rejected");
    check(!sys.editWaitingCase(103, "Bilal", "Burn", 4, 9, message)
          && !sys.editWaitingCase(103, "Bilal", "Burn", 9, 3, message)
          && !sys.editWaitingCase(103, "Bil al", "Burn", 4, 3, message)
          && !sys.editWaitingCase(103, "Bilal", "", 4, 3, message),
          "invalid new details are rejected");
    const Emergency* unchanged = sys.findEmergency(103);
    check(unchanged != nullptr && unchanged->severity == 3 && unchanged->location == 4
          && unchanged->patientName == "Bilal" && waitingOrderToString(sys) == "104 105 106 101 102 103",
          "rejected edits changed nothing");
}

void testCancelling(System& sys) {
    std::cout << "--- Cancelling ---" << std::endl;
    std::string message;

    check(sys.cancelWaitingCase(104, message) && sys.findEmergency(104) == nullptr
          && waitingOrderToString(sys) == "105 106 101 102 103"
          && sys.getWaitingCount() == 5 && sys.getActiveCount() == 5,
          "cancel the top case");
    check(sys.cancelWaitingCase(102, message) && waitingOrderToString(sys) == "105 106 101 103",
          "cancel a case in the middle");
    check(!sys.cancelWaitingCase(104, message) && contains(message, "not found")
          && !sys.cancelWaitingCase(999, message), "cancelling a missing or already cancelled case is rejected");
    check(sys.getWaitingCount() == 4 && sys.getActiveCount() == 4, "counts match after cancelling");
    check(sys.addEmergency(104, "New", "Fall", 0, 2, message) && sys.findEmergency(104)->sequence == 7
          && waitingOrderToString(sys) == "105 106 101 103 104",
          "a cancelled ID can be used again and gets a new arrival number");
}

void testManyCases() {
    std::cout << "--- Many cases ---" << std::endl;
    System big;
    big.getGraph().reset(3);
    std::string message;

    bool allAdded = true;
    for (int i = 1; i <= 200; i++) {
        if (!big.addEmergency(i, "P", "T", i % 3, (i % 5) + 1, message)) {
            allAdded = false;
        }
    }
    check(allAdded && big.getWaitingCount() == 200 && orderIsCorrect(big),
          "200 cases added and the waiting order is correct");

    bool cancelledAll = true;
    for (int i = 3; i <= 200; i += 3) {
        if (!big.cancelWaitingCase(i, message)) {
            cancelledAll = false;
        }
    }
    bool editsOk = true;
    for (int i = 7; i <= 200; i += 7) {
        if (i % 3 != 0 && !big.editWaitingCase(i, "P", "T", i % 3, ((i * 3) % 5) + 1, message)) {
            editsOk = false;
        }
    }
    check(cancelledAll && editsOk && big.getWaitingCount() == 134 && big.getActiveCount() == 134
          && orderIsCorrect(big), "after 66 cancellations and many edits the order is still correct");
}

int main() {
    System sys;
    testSetup(sys);
    testAdding(sys);
    testEditing(sys);
    testCancelling(sys);
    testManyCases();
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}