// Generic binary heap (priority queue) ordered by T::hasHigherPriority.
#ifndef HEAP_H
#define HEAP_H

// T must have a default constructor and:
//   bool hasHigherPriority(const T& other) const;
template <typename T>
class Heap {
private:
    T* items;
    int count;
    int capacity;

    void swapItems(int a, int b) {
        T temp = items[a];
        items[a] = items[b];
        items[b] = temp;
    }

    void grow() {
        int newCapacity = capacity * 2;
        T* bigger = new T[newCapacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = items[i];
        }
        delete[] items;
        items = bigger;
        capacity = newCapacity;
    }

    // Moves the item at index up while it beats its parent. Returns its final index.
    int siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (items[index].hasHigherPriority(items[parent])) {
                swapItems(index, parent);
                index = parent;
            } else {
                break;
            }
        }
        return index;
    }

    // Moves the item at index down while a child beats it.
    void siftDown(int index) {
        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int best = index;
            if (left < count && items[left].hasHigherPriority(items[best])) {
                best = left;
            }
            if (right < count && items[right].hasHigherPriority(items[best])) {
                best = right;
            }
            if (best == index) {
                break;
            }
            swapItems(index, best);
            index = best;
        }
    }

    // After a change at index, the item may need to go up or down, never both.
    void restoreOrder(int index) {
        int newIndex = siftUp(index);
        if (newIndex == index) {
            siftDown(index);
        }
    }

    void copyFrom(const Heap<T>& other) {
        capacity = other.capacity;
        count = other.count;
        items = new T[capacity];
        for (int i = 0; i < count; i++) {
            items[i] = other.items[i];
        }
    }

public:
    Heap() : items(nullptr), count(0), capacity(16) {
        items = new T[capacity];
    }

    Heap(const Heap<T>& other) {
        copyFrom(other);
    }

    Heap<T>& operator=(const Heap<T>& other) {
        if (this != &other) {
            delete[] items;
            copyFrom(other);
        }
        return *this;
    }

    ~Heap() {
        delete[] items;
    }

    // O(log n)
    void insert(const T& value) {
        if (count == capacity) {
            grow();
        }
        items[count] = value;
        count++;
        siftUp(count - 1);
    }

    // Look at the top without removing it. Check isEmpty() first.
    const T& peek() const {
        return items[0];
    }

    // O(log n). Returns false if the heap is empty.
    bool removeTop(T& result) {
        if (count == 0) {
            return false;
        }
        result = items[0];
        items[0] = items[count - 1];
        count--;
        if (count > 0) {
            siftDown(0);
        }
        return true;
    }

    // Read the item at an array position (used to search for a case). O(1)
    const T& at(int index) const {
        return items[index];
    }

    // Remove the item at any position. O(log n)
    bool removeAt(int index) {
        if (index < 0 || index >= count) {
            return false;
        }
        items[index] = items[count - 1];
        count--;
        if (index < count) {
            restoreOrder(index);
        }
        return true;
    }

    // Replace the item at any position and fix the order. O(log n)
    bool replaceAt(int index, const T& newValue) {
        if (index < 0 || index >= count) {
            return false;
        }
        items[index] = newValue;
        restoreOrder(index);
        return true;
    }

    void clear() { count = 0; }
    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
};

#endif