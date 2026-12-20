// Singly linked list with tail pointer for O(1) head/tail insertions.
#ifndef LINKEDLIST_H
#define LINKEDLIST_H

template <typename T>
struct ListNode {
    T data;
    ListNode<T>* next;

    ListNode(const T& value) : data(value), next(nullptr) {}
};

template <typename T>
class LinkedList {
private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;

    void copyFrom(const LinkedList<T>& other) {
        head = nullptr;
        tail = nullptr;
        count = 0;
        for (ListNode<T>* current = other.head; current != nullptr; current = current->next) {
            insertAtTail(current->data);
        }
    }

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    LinkedList(const LinkedList<T>& other) {
        copyFrom(other);
    }

    LinkedList<T>& operator=(const LinkedList<T>& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    ~LinkedList() {
        clear();
    }

    // O(1)
    void insertAtHead(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        node->next = head;
        head = node;
        if (tail == nullptr) {
            tail = node;
        }
        count++;
    }

    // O(1) because we keep a tail pointer
    void insertAtTail(const T& value) {
        ListNode<T>* node = new ListNode<T>(value);
        if (tail == nullptr) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        count++;
    }

    // Removes the first node equal to value. O(n). Needs operator== on T.
    bool remove(const T& value) {
        ListNode<T>* previous = nullptr;
        ListNode<T>* current = head;
        while (current != nullptr) {
            if (current->data == value) {
                if (previous == nullptr) {
                    head = current->next;
                } else {
                    previous->next = current->next;
                }
                if (current == tail) {
                    tail = previous;
                }
                delete current;
                count--;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    void clear() {
        while (head != nullptr) {
            ListNode<T>* next = head->next;
            delete head;
            head = next;
        }
        tail = nullptr;
        count = 0;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    ListNode<T>* getHead() const { return head; }
};

#endif