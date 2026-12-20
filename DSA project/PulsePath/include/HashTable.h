// Chained hash table keyed by int with automatic rehashing.
#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "LinkedList.h"

template <typename T>
struct HashEntry {
    int key;
    T value;

    HashEntry(int k, const T& v) : key(k), value(v) {}

    // Two entries are the same if their keys match (used by LinkedList::remove)
    bool operator==(const HashEntry<T>& other) const {
        return key == other.key;
    }
};

template <typename T>
class HashTable {
private:
    LinkedList< HashEntry<T> >* buckets;
    int bucketTotal;
    int count;

    static int indexFor(int key, int bucketTotal) {
        int index = key % bucketTotal;
        if (index < 0) {
            index += bucketTotal;
        }
        return index;
    }

    HashEntry<T>* findEntry(int key) const {
        int index = indexFor(key, bucketTotal);
        for (ListNode< HashEntry<T> >* current = buckets[index].getHead();
             current != nullptr; current = current->next) {
            if (current->data.key == key) {
                return &current->data;
            }
        }
        return nullptr;
    }

    // Doubles the number of buckets and moves every entry to its new bucket
    void rehash() {
        int newTotal = bucketTotal * 2 + 1;
        LinkedList< HashEntry<T> >* newBuckets = new LinkedList< HashEntry<T> >[newTotal];
        for (int i = 0; i < bucketTotal; i++) {
            for (ListNode< HashEntry<T> >* current = buckets[i].getHead();
                 current != nullptr; current = current->next) {
                int index = indexFor(current->data.key, newTotal);
                newBuckets[index].insertAtHead(current->data);
            }
        }
        delete[] buckets;
        buckets = newBuckets;
        bucketTotal = newTotal;
    }

    void copyFrom(const HashTable<T>& other) {
        bucketTotal = other.bucketTotal;
        count = other.count;
        buckets = new LinkedList< HashEntry<T> >[bucketTotal];
        for (int i = 0; i < bucketTotal; i++) {
            buckets[i] = other.buckets[i];
        }
    }

public:
    HashTable(int initialBuckets = 11) : buckets(nullptr), bucketTotal(initialBuckets), count(0) {
        if (bucketTotal < 1) {
            bucketTotal = 11;
        }
        buckets = new LinkedList< HashEntry<T> >[bucketTotal];
    }

    HashTable(const HashTable<T>& other) {
        copyFrom(other);
    }

    HashTable<T>& operator=(const HashTable<T>& other) {
        if (this != &other) {
            delete[] buckets;
            copyFrom(other);
        }
        return *this;
    }

    ~HashTable() {
        delete[] buckets;
    }

    // Returns false if the key already exists. O(1) average.
    bool insert(int key, const T& value) {
        if (findEntry(key) != nullptr) {
            return false;
        }
        if ((count + 1) * 4 > bucketTotal * 3) {
            rehash();
        }
        int index = indexFor(key, bucketTotal);
        buckets[index].insertAtHead(HashEntry<T>(key, value));
        count++;
        return true;
    }

    // Returns a pointer to the stored value, or nullptr if the key is missing. O(1) average.
    T* find(int key) const {
        HashEntry<T>* entry = findEntry(key);
        if (entry == nullptr) {
            return nullptr;
        }
        return &entry->value;
    }

    bool contains(int key) const {
        return findEntry(key) != nullptr;
    }

    // Replaces the value of an existing key. Returns false if the key is missing.
    bool update(int key, const T& newValue) {
        HashEntry<T>* entry = findEntry(key);
        if (entry == nullptr) {
            return false;
        }
        entry->value = newValue;
        return true;
    }

    // Returns false if the key is missing. O(1) average.
    bool remove(int key) {
        HashEntry<T>* entry = findEntry(key);
        if (entry == nullptr) {
            return false;
        }
        HashEntry<T> copy = *entry;
        int index = indexFor(key, bucketTotal);
        buckets[index].remove(copy);
        count--;
        return true;
    }

    void clear() {
        for (int i = 0; i < bucketTotal; i++) {
            buckets[i].clear();
        }
        count = 0;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }

    // For walking over every entry (display, save)
    int bucketCount() const { return bucketTotal; }
    const LinkedList< HashEntry<T> >& bucketAt(int index) const { return buckets[index]; }
};

#endif