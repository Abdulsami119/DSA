#include <iostream>
#include <sstream>
#include <string>
#include "LinkedList.h"
#include "Heap.h"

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

struct WaitingEntry {
    int caseId;
    int severity;
    int sequence;

    WaitingEntry() : caseId(0), severity(0), sequence(0) {}
    WaitingEntry(int id, int sev, int seq) : caseId(id), severity(sev), sequence(seq) {}

    bool hasHigherPriority(const WaitingEntry& other) const {
        if (severity != other.severity) {
            return severity > other.severity;
        }
        return sequence < other.sequence;
    }
};

std::string popAllToString(Heap<WaitingEntry>& heap) {
    std::stringstream out;
    WaitingEntry entry;
    bool first = true;
    while (heap.removeTop(entry)) {
        if (!first) {
            out << " ";
        }
        out << entry.caseId;
        first = false;
    }
    return out.str();
}

int findIndexOfCase(const Heap<WaitingEntry>& heap, int caseId) {
    for (int i = 0; i < heap.size(); i++) {
        if (heap.at(i).caseId == caseId) {
            return i;
        }
    }
    return -1;
}

void testLinkedList() {
    std::cout << "--- Linked list ---" << std::endl;
    LinkedList<int> list;
    check(list.isEmpty() && list.size() == 0, "new list is empty");

    list.insertAtHead(10);
    list.insertAtHead(20);
    list.insertAtTail(5);
    check(listToString(list) == "20 10 5", "head and tail inserts give order 20 10 5");
    check(list.size() == 3, "size is 3");

    check(list.remove(10) && listToString(list) == "20 5", "remove middle node");
    check(!list.remove(99), "remove missing value returns false");
    list.remove(20);
    check(listToString(list) == "5", "remove head node");

    list.insertAtTail(7);
    list.remove(7);
    list.insertAtTail(8);
    check(listToString(list) == "5 8", "tail pointer correct after removing tail");

    LinkedList<int> copy(list);
    copy.insertAtTail(1);
    check(listToString(list) == "5 8" && listToString(copy) == "5 8 1",
          "copy constructor is independent");

    LinkedList<int> other;
    other.insertAtHead(100);
    other = list;
    check(listToString(other) == "5 8", "assignment copies list");

    LinkedList<int>& same = other;
    other = same;
    check(listToString(other) == "5 8", "self-assignment is safe");

    list.clear();
    check(list.isEmpty() && list.getHead() == nullptr, "clear empties the list");
    list.insertAtTail(3);
    check(listToString(list) == "3", "list works again after clear");
}

void testHeap() {
    std::cout << "--- Heap ---" << std::endl;
    Heap<WaitingEntry> heap;
    WaitingEntry entry;
    check(!heap.removeTop(entry), "removeTop on empty heap returns false");

    heap.insert(WaitingEntry(101, 3, 1));
    heap.insert(WaitingEntry(102, 5, 2));
    heap.insert(WaitingEntry(103, 3, 3));
    heap.insert(WaitingEntry(104, 5, 4));
    heap.insert(WaitingEntry(105, 1, 5));
    heap.insert(WaitingEntry(106, 4, 6));
    check(heap.peek().caseId == 102, "peek shows highest severity, earliest arrival");
    check(popAllToString(heap) == "102 104 106 101 103 105",
          "pop order: severity first, then arrival");
    check(heap.isEmpty(), "heap is empty after popping everything");

    for (int i = 1; i <= 100; i++) {
        heap.insert(WaitingEntry(i, (i % 5) + 1, i));
    }
    check(heap.size() == 100, "heap grows past its initial capacity");
    bool orderOk = true;
    WaitingEntry previous;
    WaitingEntry current;
    heap.removeTop(previous);
    while (heap.removeTop(current)) {
        if (current.hasHigherPriority(previous)) {
            orderOk = false;
        }
        previous = current;
    }
    check(orderOk, "100 entries come out in priority order");

    heap.insert(WaitingEntry(1, 2, 1));
    heap.insert(WaitingEntry(2, 4, 2));
    heap.insert(WaitingEntry(3, 3, 3));
    heap.insert(WaitingEntry(4, 1, 4));
    heap.replaceAt(findIndexOfCase(heap, 3), WaitingEntry(3, 5, 3));
    check(heap.peek().caseId == 3, "raising severity moves the case to the top");
    heap.replaceAt(findIndexOfCase(heap, 3), WaitingEntry(3, 1, 3));
    check(popAllToString(heap) == "2 1 3 4", "lowering severity puts the case in the right place");

    heap.insert(WaitingEntry(1, 2, 1));
    heap.insert(WaitingEntry(2, 4, 2));
    heap.insert(WaitingEntry(3, 3, 3));
    heap.insert(WaitingEntry(4, 1, 4));
    heap.removeAt(findIndexOfCase(heap, 2));
    check(popAllToString(heap) == "3 1 4", "removeAt (cancel) keeps heap ordered");
    check(!heap.removeAt(0) && !heap.removeAt(-1), "removeAt with invalid index returns false");

    heap.insert(WaitingEntry(7, 2, 1));
    heap.insert(WaitingEntry(8, 5, 2));
    heap.insert(WaitingEntry(9, 3, 3));
    Heap<WaitingEntry> copy(heap);
    popAllToString(copy);
    check(heap.size() == 3 && heap.peek().caseId == 8, "copy constructor is independent");

    Heap<WaitingEntry> assigned;
    assigned.insert(WaitingEntry(50, 1, 1));
    assigned = heap;
    check(assigned.size() == 3 && assigned.peek().caseId == 8, "assignment copies the heap");
}

int main() {
    testLinkedList();
    testHeap();
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}