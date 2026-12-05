#ifndef AVL_H
#define AVL_H

#include <iostream>
#include <string>
#include <cctype>
#include <cstddef>

// Makes a title safe to use as an AVL key: lowercase, no leading/trailing
// spaces, and any run of spaces/tabs collapsed into a single space.
// "  Property   Ownership ACT " -> "property ownership act"
// The original title stays untouched in the Document record for display.
inline std::string normalizeTitle(const std::string& title)
{
    std::string result;
    bool pendingSpace = false;

    for (std::size_t i = 0; i < title.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(title[i]);
        if (std::isspace(c))
        {
            if (!result.empty())
            {
                pendingSpace = true;
            }
        }
        else
        {
            if (pendingSpace)
            {
                result += ' ';
                pendingSpace = false;
            }
            result += static_cast<char>(std::tolower(c));
        }
    }
    return result;
}

// Self-balancing binary search tree (AVL), written as a template so the real
// index uses AVL<std::string> (normalized titles) and the BST vs AVL demo can
// use the same key type as the BST.
//
// Each node stores a key plus the ID of the document it points to; the full
// record stays in DocumentManager.
//
// Height convention (same as BST): empty tree = 0, leaf = 1.
// Balance factor = height(left) - height(right); allowed values are -1, 0, 1.
template <typename K>
class AVL
{
private:
    struct Node
    {
        K key;
        int documentId;
        int height;
        Node* left;
        Node* right;
        Node(const K& k, int id)
            : key(k), documentId(id), height(1), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int count;

    // ---------- small helpers ----------
    static int heightOf(const Node* node)
    {
        return node == nullptr ? 0 : node->height;
    }

    static int maxOf(int a, int b)
    {
        return a > b ? a : b;
    }

    static void updateHeight(Node* node)
    {
        node->height = 1 + maxOf(heightOf(node->left), heightOf(node->right));
    }

    static int balanceOf(const Node* node)
    {
        return node == nullptr ? 0 : heightOf(node->left) - heightOf(node->right);
    }

    // ---------- rotations ----------
    // rightRotate(y): y's left child x moves up and y becomes x's right child.
    // x's old right subtree (middle) becomes y's new left subtree.
    //     before: y(left = x(A, middle), right = C)
    //     after : x(left = A, right = y(middle, C))
    static Node* rightRotate(Node* y)
    {
        Node* x = y->left;
        Node* middle = x->right;

        x->right = y;
        y->left = middle;

        updateHeight(y);   // y is now lower, so update it FIRST
        updateHeight(x);
        return x;          // x is the new root of this subtree
    }

    // leftRotate(x): x's right child y moves up and x becomes y's left child.
    // y's old left subtree (middle) becomes x's new right subtree.
    //     before: x(left = A, right = y(middle, C))
    //     after : y(left = x(A, middle), right = C)
    static Node* leftRotate(Node* x)
    {
        Node* y = x->right;
        Node* middle = y->left;

        y->left = x;
        x->right = middle;

        updateHeight(x);   // x is now lower, so update it FIRST
        updateHeight(y);
        return y;
    }

    // Fixes the height of 'node' and rotates if it is out of balance.
    // Works for both insertion and deletion.
    static Node* rebalance(Node* node)
    {
        updateHeight(node);
        int balance = balanceOf(node);

        if (balance > 1)                       // left side too heavy
        {
            if (balanceOf(node->left) < 0)     // LR case: fix the child first
            {
                node->left = leftRotate(node->left);
            }
            return rightRotate(node);          // LL case (or second step of LR)
        }

        if (balance < -1)                      // right side too heavy
        {
            if (balanceOf(node->right) > 0)    // RL case: fix the child first
            {
                node->right = rightRotate(node->right);
            }
            return leftRotate(node);           // RR case (or second step of RL)
        }

        return node;
    }

    // ---------- recursive workers ----------
    Node* insertNode(Node* node, const K& key, int documentId, bool& inserted)
    {
        if (node == nullptr)
        {
            inserted = true;
            return new Node(key, documentId);
        }

        if (key < node->key)
        {
            node->left = insertNode(node->left, key, documentId, inserted);
        }
        else if (node->key < key)
        {
            node->right = insertNode(node->right, key, documentId, inserted);
        }
        else
        {
            return node;                       // duplicate key: change nothing
        }

        return rebalance(node);
    }

    static Node* minNode(Node* node)
    {
        while (node->left != nullptr)
        {
            node = node->left;
        }
        return node;
    }

    Node* removeNode(Node* node, const K& key, bool& removed)
    {
        if (node == nullptr)
        {
            return nullptr;                    // key not found
        }

        if (key < node->key)
        {
            node->left = removeNode(node->left, key, removed);
        }
        else if (node->key < key)
        {
            node->right = removeNode(node->right, key, removed);
        }
        else
        {
            removed = true;

            if (node->left == nullptr)         // leaf or only a right child
            {
                Node* child = node->right;
                delete node;
                return child;
            }
            if (node->right == nullptr)        // only a left child
            {
                Node* child = node->left;
                delete node;
                return child;
            }

            // Two children: copy the inorder successor into this node, then
            // delete the successor from the right subtree.
            // (Copy the key first: the successor node is about to be deleted.)
            Node* successor = minNode(node->right);
            K successorKey = successor->key;
            int successorId = successor->documentId;

            node->key = successorKey;
            node->documentId = successorId;

            bool dummy = false;
            node->right = removeNode(node->right, successorKey, dummy);
        }

        return rebalance(node);                // fix every ancestor on the way up
    }

    void inorderNode(const Node* node, std::ostream& out) const
    {
        if (node == nullptr) return;
        inorderNode(node->left, out);
        out << node->key << " ";
        inorderNode(node->right, out);
    }

    void preorderNode(const Node* node, std::ostream& out) const
    {
        if (node == nullptr) return;
        out << node->key << " ";
        preorderNode(node->left, out);
        preorderNode(node->right, out);
    }

    void fillIdsNode(const Node* node, int* arr, int maxSize, int& index) const
    {
        if (node == nullptr) return;
        fillIdsNode(node->left, arr, maxSize, index);
        if (index < maxSize)
        {
            arr[index] = node->documentId;
            index++;
        }
        fillIdsNode(node->right, arr, maxSize, index);
    }

    // Used only by isValid(): checks ordering, balance and stored heights.
    // low/high are the exclusive bounds every key in this subtree must respect.
    bool checkNode(const Node* node, const K* low, const K* high,
                   int& computedHeight, int& nodeCount) const
    {
        if (node == nullptr)
        {
            computedHeight = 0;
            return true;
        }
        if (low != nullptr && !(*low < node->key)) return false;
        if (high != nullptr && !(node->key < *high)) return false;

        int leftHeight = 0;
        int rightHeight = 0;
        if (!checkNode(node->left, low, &node->key, leftHeight, nodeCount)) return false;
        if (!checkNode(node->right, &node->key, high, rightHeight, nodeCount)) return false;

        int difference = leftHeight - rightHeight;
        if (difference > 1 || difference < -1) return false;

        computedHeight = 1 + maxOf(leftHeight, rightHeight);
        nodeCount++;
        return computedHeight == node->height;
    }

    void clearNode(Node* node)
    {
        if (node == nullptr) return;
        clearNode(node->left);
        clearNode(node->right);
        delete node;
    }

public:
    AVL() : root(nullptr), count(0) {}

    ~AVL() { clear(); }

    // Owns raw pointers, so copying is not allowed.
    AVL(const AVL&) = delete;
    AVL& operator=(const AVL&) = delete;

    // Returns false (and changes nothing) if the key already exists.
    bool insert(const K& key, int documentId)
    {
        bool inserted = false;
        root = insertNode(root, key, documentId, inserted);
        if (inserted) count++;
        return inserted;
    }

    // On success returns true and puts the document ID into documentId.
    bool search(const K& key, int& documentId) const
    {
        const Node* node = root;
        while (node != nullptr)
        {
            if (key < node->key)
            {
                node = node->left;
            }
            else if (node->key < key)
            {
                node = node->right;
            }
            else
            {
                documentId = node->documentId;
                return true;
            }
        }
        return false;
    }

    bool contains(const K& key) const
    {
        int ignored = 0;
        return search(key, ignored);
    }

    // Returns false if the key does not exist.
    bool remove(const K& key)
    {
        bool removed = false;
        root = removeNode(root, key, removed);
        if (removed) count--;
        return removed;
    }

    int height() const { return heightOf(root); }     // O(1): stored in the root
    int size() const { return count; }
    bool isEmpty() const { return root == nullptr; }

    void inorder(std::ostream& out = std::cout) const { inorderNode(root, out); }
    void preorder(std::ostream& out = std::cout) const { preorderNode(root, out); }

    // Copies document IDs in key (alphabetical) order into arr, at most
    // maxSize of them. Returns how many were copied.
    int fillInorderIds(int* arr, int maxSize) const
    {
        int index = 0;
        fillIdsNode(root, arr, maxSize, index);
        return index;
    }

    // Debug/testing helper: true only if the tree is a valid BST, every
    // balance factor is -1/0/1, every stored height is correct, and the
    // node count matches size().
    bool isValid() const
    {
        int computedHeight = 0;
        int nodeCount = 0;
        if (!checkNode(root, nullptr, nullptr, computedHeight, nodeCount)) return false;
        return nodeCount == count;
    }

    void clear()
    {
        clearNode(root);
        root = nullptr;
        count = 0;
    }
};

#endif
