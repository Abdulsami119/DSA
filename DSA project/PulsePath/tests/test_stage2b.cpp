#include <iostream>
#include <string>
#include "HashTable.h"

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

int countEntries(const HashTable<int>& table) {
    int total = 0;
    for (int i = 0; i < table.bucketCount(); i++) {
        for (ListNode< HashEntry<int> >* current = table.bucketAt(i).getHead();
             current != nullptr; current = current->next) {
            total++;
        }
    }
    return total;
}

void testBasicOperations() {
    std::cout << "--- Basic operations ---" << std::endl;
    HashTable<std::string> table;
    check(table.isEmpty() && table.find(1) == nullptr, "new table is empty");

    check(table.insert(5, "five") && *table.find(5) == "five", "insert then find");
    check(!table.insert(5, "other") && *table.find(5) == "five" && table.size() == 1,
          "duplicate key rejected, original kept");

    // With 11 buckets, keys 1, 12 and 23 all go to bucket 1 (a collision chain)
    table.insert(1, "one");
    table.insert(12, "twelve");
    table.insert(23, "twenty-three");
    check(table.size() == 4 && *table.find(1) == "one" && *table.find(12) == "twelve"
          && *table.find(23) == "twenty-three", "keys 1, 12, 23 collide but are all found");

    *table.find(12) = "changed";
    check(*table.find(12) == "changed", "changing a value through the returned pointer");
    check(table.update(23, "new") && *table.find(23) == "new", "update replaces the value");
    check(!table.update(99, "x") && !table.contains(99), "update of a missing key returns false");

    check(table.remove(12) && table.find(12) == nullptr && table.contains(1)
          && table.contains(23) && table.size() == 3, "remove from the middle of a chain");
    check(!table.remove(12), "remove of a missing key returns false");

    table.remove(23);
    table.remove(1);
    check(table.size() == 1 && table.contains(5), "remove head and tail of a chain");

    table.insert(-3, "negative");
    check(*table.find(-3) == "negative", "negative key works");
}

void testGrowthAndCopying() {
    std::cout << "--- Growth and copying ---" << std::endl;
    HashTable<int> big;
    for (int i = 1; i <= 100; i++) {
        big.insert(i, i * 2);
    }
    check(big.size() == 100, "100 inserts give size 100");

    bool allCorrect = true;
    for (int i = 1; i <= 100; i++) {
        int* value = big.find(i);
        if (value == nullptr || *value != i * 2) {
            allCorrect = false;
        }
    }
    check(allCorrect, "all 100 keys found with correct values after rehashing");
    check(big.bucketCount() > 11, "table grew beyond its starting 11 buckets");
    check(countEntries(big) == 100, "walking all buckets visits 100 entries");

    HashTable<int> copy(big);
    copy.remove(1);
    check(big.contains(1) && !copy.contains(1) && big.size() == 100 && copy.size() == 99,
          "copy constructor is independent");

    HashTable<int> assigned;
    assigned.insert(500, 1);
    assigned = big;
    check(assigned.size() == 100 && !assigned.contains(500) && assigned.contains(100),
          "assignment copies the table");

    big.clear();
    check(big.isEmpty() && big.find(1) == nullptr && countEntries(big) == 0,
          "clear empties the table");
}

int main() {
    testBasicOperations();
    testGrowthAndCopying();
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}