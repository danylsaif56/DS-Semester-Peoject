#ifndef BST_H
#define BST_H

#include <iostream>

// Binary Search Tree, written as a template so the SAME class can hold
// integer IDs (the real index) and strings (the BST vs AVL demo later).
// Templates must live entirely in the header, so there is no BST.cpp.
//
// Height convention (same as the AVL tree): empty tree = 0, leaf = 1.
template <typename K>
class BST
{
private:
    struct Node
    {
        K key;
        Node* left;
        Node* right;
        Node(const K& k) : key(k), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int count;

    Node* insertNode(Node* node, const K& key, bool& inserted)
    {
        if (node == nullptr)
        {
            inserted = true;
            return new Node(key);
        }
        if (key < node->key)
        {
            node->left = insertNode(node->left, key, inserted);
        }
        else if (node->key < key)
        {
            node->right = insertNode(node->right, key, inserted);
        }
        // else: equal key -> duplicate, do nothing (inserted stays false)
        return node;
    }

    bool searchNode(const Node* node, const K& key) const
    {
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
                return true;
            }
        }
        return false;
    }

    Node* minNode(Node* node) const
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
            return nullptr;                       // key not found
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

            // Case 1: leaf. Case 2a: only a right child.
            if (node->left == nullptr)
            {
                Node* child = node->right;
                delete node;
                return child;
            }
            // Case 2b: only a left child.
            if (node->right == nullptr)
            {
                Node* child = node->left;
                delete node;
                return child;
            }

            // Case 3: two children. Copy the inorder successor's key into
            // this node, then delete the successor from the right subtree.
            Node* successor = minNode(node->right);
            node->key = successor->key;
            bool dummy = false;
            node->right = removeNode(node->right, successor->key, dummy);
        }
        return node;
    }

    int heightNode(const Node* node) const
    {
        if (node == nullptr)
        {
            return 0;
        }
        int leftHeight = heightNode(node->left);
        int rightHeight = heightNode(node->right);
        return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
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

    void postorderNode(const Node* node, std::ostream& out) const
    {
        if (node == nullptr) return;
        postorderNode(node->left, out);
        postorderNode(node->right, out);
        out << node->key << " ";
    }

    void fillNode(const Node* node, K* arr, int maxSize, int& index) const
    {
        if (node == nullptr) return;
        fillNode(node->left, arr, maxSize, index);
        if (index < maxSize)
        {
            arr[index] = node->key;
            index++;
        }
        fillNode(node->right, arr, maxSize, index);
    }

    void clearNode(Node* node)
    {
        if (node == nullptr) return;
        clearNode(node->left);
        clearNode(node->right);
        delete node;
    }

public:
    BST() : root(nullptr), count(0) {}

    ~BST() { clear(); }

    // Owns raw pointers, so copying is not allowed.
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    // Returns false if the key already exists.
    bool insert(const K& key)
    {
        bool inserted = false;
        root = insertNode(root, key, inserted);
        if (inserted) count++;
        return inserted;
    }

    bool search(const K& key) const { return searchNode(root, key); }

    // Returns false if the key does not exist.
    bool remove(const K& key)
    {
        bool removed = false;
        root = removeNode(root, key, removed);
        if (removed) count--;
        return removed;
    }

    int height() const { return heightNode(root); }
    int size() const { return count; }
    bool isEmpty() const { return root == nullptr; }

    void inorder(std::ostream& out = std::cout) const { inorderNode(root, out); }
    void preorder(std::ostream& out = std::cout) const { preorderNode(root, out); }
    void postorder(std::ostream& out = std::cout) const { postorderNode(root, out); }

    // Copies keys in ascending order into arr (at most maxSize).
    // Returns how many were copied. Useful for the consistency check.
    int fillInorder(K* arr, int maxSize) const
    {
        int index = 0;
        fillNode(root, arr, maxSize, index);
        return index;
    }

    void clear()
    {
        clearNode(root);
        root = nullptr;
        count = 0;
    }
};

#endif
