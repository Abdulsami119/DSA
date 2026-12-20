// Self-balancing AVL binary search tree keyed by int (used for discharged history).
#ifndef AVLTREE_H
#define AVLTREE_H

template <typename T>
struct AVLNode {
    int key;
    T value;
    AVLNode<T>* left;
    AVLNode<T>* right;
    int height;

    AVLNode(int k, const T& v) : key(k), value(v), left(nullptr), right(nullptr), height(1) {}
};

template <typename T>
class AVLTree {
private:
    typedef AVLNode<T> Node;

    Node* root;
    int count;

    // A missing child has height 0, a leaf has height 1
    static int heightOf(const Node* node) {
        if (node == nullptr) {
            return 0;
        }
        return node->height;
    }

    static int balanceFactor(const Node* node) {
        return heightOf(node->left) - heightOf(node->right);
    }

    static void updateHeight(Node* node) {
        int leftHeight = heightOf(node->left);
        int rightHeight = heightOf(node->right);
        node->height = (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
    }

    // Right rotation: the left child x of y becomes the new top.
    // Before: y has left child x (subtrees A and B) and right subtree C.
    // After:  x has left subtree A and right child y (subtrees B and C).
    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        updateHeight(y);
        updateHeight(x);
        return x;
    }

    // Left rotation: the right child y of x becomes the new top.
    // Before: x has left subtree A and right child y (subtrees B and C).
    // After:  y has left child x (subtrees A and B) and right subtree C.
    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    // Fixes the height of this node and rotates if it is out of balance.
    // Returns the node that is now at the top of this subtree.
    static Node* rebalance(Node* node) {
        updateHeight(node);
        int balance = balanceFactor(node);

        if (balance > 1) {
            // Left side is too tall. If the left child leans right, that is the left-right case.
            if (balanceFactor(node->left) < 0) {
                node->left = rotateLeft(node->left);
            }
            return rotateRight(node);
        }
        if (balance < -1) {
            // Right side is too tall. If the right child leans left, that is the right-left case.
            if (balanceFactor(node->right) > 0) {
                node->right = rotateRight(node->right);
            }
            return rotateLeft(node);
        }
        return node;
    }

    static Node* insertNode(Node* node, int key, const T& value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            return new Node(key, value);
        }
        if (key < node->key) {
            node->left = insertNode(node->left, key, value, inserted);
        } else if (key > node->key) {
            node->right = insertNode(node->right, key, value, inserted);
        } else {
            inserted = false;
            return node;
        }
        return rebalance(node);
    }

    static Node* removeNode(Node* node, int key, bool& removed) {
        if (node == nullptr) {
            removed = false;
            return nullptr;
        }
        if (key < node->key) {
            node->left = removeNode(node->left, key, removed);
        } else if (key > node->key) {
            node->right = removeNode(node->right, key, removed);
        } else {
            removed = true;
            if (node->left == nullptr || node->right == nullptr) {
                // Zero or one child: the child (or nothing) takes this node's place
                Node* child = (node->left != nullptr) ? node->left : node->right;
                delete node;
                return child;
            }
            // Two children: copy the in-order successor here, then delete the successor
            Node* successor = node->right;
            while (successor->left != nullptr) {
                successor = successor->left;
            }
            node->key = successor->key;
            node->value = successor->value;
            bool ignored = false;
            node->right = removeNode(node->right, successor->key, ignored);
        }
        return rebalance(node);
    }

    Node* findNode(int key) const {
        Node* current = root;
        while (current != nullptr) {
            if (key == current->key) {
                return current;
            }
            if (key < current->key) {
                current = current->left;
            } else {
                current = current->right;
            }
        }
        return nullptr;
    }

    template <typename Visitor>
    static void inOrderFrom(const Node* node, Visitor& visit) {
        if (node == nullptr) {
            return;
        }
        inOrderFrom(node->left, visit);
        visit(node->key, node->value);
        inOrderFrom(node->right, visit);
    }

    static void destroy(Node* node) {
        if (node == nullptr) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    static Node* copyTree(const Node* node) {
        if (node == nullptr) {
            return nullptr;
        }
        Node* copy = new Node(node->key, node->value);
        copy->left = copyTree(node->left);
        copy->right = copyTree(node->right);
        copy->height = node->height;
        return copy;
    }

    // Used by isValid. Checks order, stored heights and balance factors.
    static bool verify(const Node* node, int& heightOut, bool& hasLast, int& lastKey, int& seen) {
        if (node == nullptr) {
            heightOut = 0;
            return true;
        }
        int leftHeight = 0;
        int rightHeight = 0;
        if (!verify(node->left, leftHeight, hasLast, lastKey, seen)) {
            return false;
        }
        if (hasLast && node->key <= lastKey) {
            return false;
        }
        hasLast = true;
        lastKey = node->key;
        seen++;
        if (!verify(node->right, rightHeight, hasLast, lastKey, seen)) {
            return false;
        }
        int difference = leftHeight - rightHeight;
        if (difference > 1 || difference < -1) {
            return false;
        }
        int correctHeight = (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
        if (node->height != correctHeight) {
            return false;
        }
        heightOut = correctHeight;
        return true;
    }

public:
    AVLTree() : root(nullptr), count(0) {}

    AVLTree(const AVLTree<T>& other) : root(copyTree(other.root)), count(other.count) {}

    AVLTree<T>& operator=(const AVLTree<T>& other) {
        if (this != &other) {
            destroy(root);
            root = copyTree(other.root);
            count = other.count;
        }
        return *this;
    }

    ~AVLTree() {
        destroy(root);
    }

    // Returns false if the key already exists. O(log n)
    bool insert(int key, const T& value) {
        bool inserted = false;
        root = insertNode(root, key, value, inserted);
        if (inserted) {
            count++;
        }
        return inserted;
    }

    // Returns false if the key is missing. O(log n)
    bool remove(int key) {
        bool removed = false;
        root = removeNode(root, key, removed);
        if (removed) {
            count--;
        }
        return removed;
    }

    // Returns a pointer to the stored value, or nullptr. O(log n)
    T* find(int key) const {
        Node* node = findNode(key);
        if (node == nullptr) {
            return nullptr;
        }
        return &node->value;
    }

    bool contains(int key) const {
        return findNode(key) != nullptr;
    }

    // Calls visit(key, value) for every node, smallest key first. O(n)
    template <typename Visitor>
    void inOrder(Visitor visit) const {
        inOrderFrom(root, visit);
    }

    void clear() {
        destroy(root);
        root = nullptr;
        count = 0;
    }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    int getHeight() const { return heightOf(root); }
    const AVLNode<T>* getRoot() const { return root; }

    // For testing: is it a correct AVL tree?
    bool isValid() const {
        int height = 0;
        bool hasLast = false;
        int lastKey = 0;
        int seen = 0;
        if (!verify(root, height, hasLast, lastKey, seen)) {
            return false;
        }
        return seen == count;
    }
};

#endif