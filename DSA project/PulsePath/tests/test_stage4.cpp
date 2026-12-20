#include <iostream>
#include <sstream>
#include <string>
#include "AVLTree.h"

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

// Visitor that writes every key, separated by spaces
struct KeyCollector {
    std::stringstream* out;
    int* count;

    void operator()(int key, const int&) const {
        if (*count > 0) {
            *out << " ";
        }
        *out << key;
        (*count)++;
    }
};

std::string keysToString(const AVLTree<int>& tree) {
    std::stringstream out;
    int count = 0;
    KeyCollector collector;
    collector.out = &out;
    collector.count = &count;
    tree.inOrder(collector);
    return out.str();
}

// "1 2 3 ... 100"
std::string numberRange(int from, int to) {
    std::stringstream out;
    for (int i = from; i <= to; i++) {
        if (i > from) {
            out << " ";
        }
        out << i;
    }
    return out.str();
}

// Keys 1 to 100 in a scrambled order (37 and 101 share no factors, so no key repeats)
void insertScrambled(AVLTree<int>& tree) {
    for (int i = 1; i <= 100; i++) {
        int key = (i * 37) % 101;
        tree.insert(key, key * 10);
    }
}

bool buildsBalancedTree(int a, int b, int c) {
    AVLTree<int> tree;
    tree.insert(a, a);
    tree.insert(b, b);
    tree.insert(c, c);
    return tree.getRoot() != nullptr && tree.getRoot()->key == 20 && tree.getHeight() == 2
        && tree.size() == 3 && tree.isValid() && keysToString(tree) == "10 20 30";
}

void testBasics() {
    std::cout << "--- Basic operations ---" << std::endl;
    AVLTree<int> tree;
    check(tree.isEmpty() && tree.size() == 0 && tree.find(1) == nullptr && tree.getHeight() == 0
          && tree.isValid() && tree.getRoot() == nullptr, "new tree is empty");

    check(tree.insert(50, 500) && *tree.find(50) == 500 && tree.size() == 1 && tree.getHeight() == 1,
          "insert then find");
    check(!tree.insert(50, 999) && *tree.find(50) == 500 && tree.size() == 1,
          "duplicate key rejected, original kept");

    tree.insert(30, 300);
    tree.insert(70, 700);
    tree.insert(20, 200);
    tree.insert(40, 400);
    check(tree.size() == 5 && keysToString(tree) == "20 30 40 50 70" && tree.isValid(),
          "in-order traversal gives 20 30 40 50 70");
    check(tree.contains(30) && !tree.contains(99) && tree.find(99) == nullptr,
          "contains and find work for present and missing keys");

    *tree.find(30) = 1;
    check(*tree.find(30) == 1, "changing a value through the returned pointer");

    AVLTree<int> empty;
    check(keysToString(empty) == "", "traversal of an empty tree visits nothing");
}

void testRotations() {
    std::cout << "--- Rotations ---" << std::endl;
    check(buildsBalancedTree(10, 20, 30), "right-right case (10, 20, 30): left rotation");
    check(buildsBalancedTree(30, 20, 10), "left-left case (30, 20, 10): right rotation");
    check(buildsBalancedTree(30, 10, 20), "left-right case (30, 10, 20): double rotation");
    check(buildsBalancedTree(10, 30, 20), "right-left case (10, 30, 20): double rotation");

    AVLTree<int> tree;
    for (int i = 1; i <= 7; i++) {
        tree.insert(i, i);
    }
    check(tree.getRoot()->key == 4 && tree.getHeight() == 3 && tree.size() == 7 && tree.isValid(),
          "inserting 1 to 7 in order gives a perfect tree: root 4, height 3");
}

void testLargerTrees() {
    std::cout << "--- Larger trees ---" << std::endl;
    AVLTree<int> ascending;
    for (int i = 1; i <= 100; i++) {
        ascending.insert(i, i);
    }
    check(ascending.size() == 100 && ascending.isValid() && ascending.getHeight() <= 8,
          "100 inserts in ascending order stay balanced (height at most 8, a plain tree gives 100)");

    AVLTree<int> descending;
    for (int i = 100; i >= 1; i--) {
        descending.insert(i, i);
    }
    check(descending.size() == 100 && descending.isValid() && descending.getHeight() <= 8,
          "100 inserts in descending order stay balanced");

    AVLTree<int> scrambled;
    insertScrambled(scrambled);
    bool allFound = true;
    for (int key = 1; key <= 100; key++) {
        int* value = scrambled.find(key);
        if (value == nullptr || *value != key * 10) {
            allFound = false;
        }
    }
    check(scrambled.size() == 100 && scrambled.isValid() && allFound,
          "100 scrambled inserts: valid tree, every key found with its value");
    check(keysToString(scrambled) == numberRange(1, 100),
          "in-order traversal of the scrambled tree gives 1 to 100 in order");
}

void testRemoval() {
    std::cout << "--- Removal ---" << std::endl;
    AVLTree<int> tree;
    int base[] = {50, 30, 70, 20, 40, 60, 80};
    for (int i = 0; i < 7; i++) {
        tree.insert(base[i], base[i] * 10);
    }

    check(tree.remove(20) && !tree.contains(20) && tree.size() == 6 && tree.isValid()
          && keysToString(tree) == "30 40 50 60 70 80", "remove a leaf (20)");
    check(tree.remove(30) && tree.size() == 5 && tree.isValid()
          && keysToString(tree) == "40 50 60 70 80", "remove a node with one child (30)");
    check(tree.remove(70) && tree.size() == 4 && tree.isValid()
          && keysToString(tree) == "40 50 60 80", "remove a node with two children (70)");
    check(tree.remove(50) && tree.size() == 3 && tree.isValid()
          && keysToString(tree) == "40 60 80", "remove the root, which has two children (50)");
    check(!tree.remove(999) && tree.size() == 3 && tree.isValid(), "removing a missing key returns false");

    AVLTree<int> single;
    single.insert(2, 2);
    single.insert(1, 1);
    single.insert(3, 3);
    single.insert(4, 4);
    single.remove(1);
    check(single.getRoot()->key == 3 && keysToString(single) == "2 3 4" && single.isValid(),
          "removal that needs a single rotation (tree 2 1 3 4, remove 1)");

    AVLTree<int> doubleRotation;
    doubleRotation.insert(2, 2);
    doubleRotation.insert(1, 1);
    doubleRotation.insert(4, 4);
    doubleRotation.insert(3, 3);
    doubleRotation.remove(1);
    check(doubleRotation.getRoot()->key == 3 && keysToString(doubleRotation) == "2 3 4"
          && doubleRotation.isValid(), "removal that needs a double rotation (tree 2 1 4 3, remove 1)");

    AVLTree<int> big;
    for (int i = 1; i <= 100; i++) {
        big.insert(i, i);
    }
    bool everyStepValid = true;
    for (int i = 1; i <= 100; i++) {
        int key = (i * 53) % 101;
        if (!big.remove(key) || !big.isValid() || big.size() != 100 - i) {
            everyStepValid = false;
        }
    }
    check(everyStepValid && big.isEmpty() && big.getHeight() == 0,
          "removing all 100 keys in scrambled order: tree valid after every removal");
    check(big.insert(7, 70) && *big.find(7) == 70 && big.size() == 1 && big.getRoot()->key == 7,
          "tree works again after being emptied");

    AVLTree<int> evens;
    for (int i = 1; i <= 100; i++) {
        evens.insert(i, i);
    }
    for (int key = 2; key <= 100; key += 2) {
        evens.remove(key);
    }
    bool oddsRemain = true;
    for (int key = 1; key <= 100; key++) {
        bool shouldExist = (key % 2 == 1);
        if (evens.contains(key) != shouldExist) {
            oddsRemain = false;
        }
    }
    check(evens.size() == 50 && evens.isValid() && oddsRemain,
          "removing every even key leaves exactly the 50 odd keys");
}

void testCopying() {
    std::cout << "--- Copying and clear ---" << std::endl;
    AVLTree<int> original;
    for (int i = 1; i <= 20; i++) {
        original.insert(i, i);
    }

    AVLTree<int> copy(original);
    copy.remove(5);
    copy.insert(100, 100);
    check(original.contains(5) && !original.contains(100) && copy.contains(100) && !copy.contains(5)
          && original.size() == 20 && copy.size() == 20 && original.isValid() && copy.isValid(),
          "copy constructor is independent");

    AVLTree<int> assigned;
    assigned.insert(500, 500);
    assigned = original;
    check(assigned.size() == 20 && !assigned.contains(500) && assigned.contains(20) && assigned.isValid(),
          "assignment copies the tree");

    AVLTree<int>& same = assigned;
    assigned = same;
    check(assigned.size() == 20 && assigned.isValid(), "self-assignment is safe");

    original.clear();
    check(original.isEmpty() && original.getHeight() == 0 && original.find(1) == nullptr
          && original.insert(3, 30) && original.size() == 1,
          "clear empties the tree and it can be used again");
}

int main() {
    testBasics();
    testRotations();
    testLargerTrees();
    testRemoval();
    testCopying();
    std::cout << std::endl;
    std::cout << "Passed: " << passed << ", Failed: " << failed << std::endl;
    return failed == 0 ? 0 : 1;
}