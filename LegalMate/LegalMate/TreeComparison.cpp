#include "TreeComparison.h"
#include "BST.h"
#include "AVL.h"
#include <iostream>

using namespace std;

static const int MAX_COMPARE_KEYS = 2000;   // keeps recursion depth safe for the BST chain

ComparisonResult compareTrees(int n)
{
    ComparisonResult result;
    result.n = 0;
    result.bstAscending = 0;
    result.avlAscending = 0;
    result.bstMixed = 0;
    result.avlMixed = 0;
    result.minimumPossible = 0;

    if (n <= 0)
    {
        return result;
    }
    if (n > MAX_COMPARE_KEYS)
    {
        n = MAX_COMPARE_KEYS;
    }
    result.n = n;

    int* keys = new int[n];
    for (int i = 0; i < n; i++)
    {
        keys[i] = i + 1;
    }

    // 1) Ascending order: the worst case for a plain BST.
    {
        BST<int> bst;
        AVL<int> avl;
        for (int i = 0; i < n; i++)
        {
            bst.insert(keys[i]);
            avl.insert(keys[i], keys[i]);
        }
        result.bstAscending = bst.height();
        result.avlAscending = avl.height();
    }

    // 2) Mixed order: shuffle the same keys with a fixed seed (Fisher-Yates),
    //    so the result is the same on every run.
    unsigned int state = 2026;
    for (int i = n - 1; i > 0; i--)
    {
        state = state * 1103515245u + 12345u;
        int j = static_cast<int>((state >> 8) % static_cast<unsigned int>(i + 1));
        int temp = keys[i];
        keys[i] = keys[j];
        keys[j] = temp;
    }
    {
        BST<int> bst;
        AVL<int> avl;
        for (int i = 0; i < n; i++)
        {
            bst.insert(keys[i]);
            avl.insert(keys[i], keys[i]);
        }
        result.bstMixed = bst.height();
        result.avlMixed = avl.height();
    }

    delete[] keys;

    // Smallest h with 2^h - 1 >= n (a perfectly full tree of height h holds 2^h - 1 nodes).
    int h = 0;
    while ((1LL << h) - 1 < n)
    {
        h++;
    }
    result.minimumPossible = h;

    return result;
}

void printTreeComparison(int n)
{
    ComparisonResult r = compareTrees(n);
    if (r.n == 0)
    {
        cout << "Nothing to compare." << endl;
        return;
    }

    cout << "\n===== BST vs AVL height comparison (" << r.n << " keys) =====" << endl;
    cout << "Order of insertion        BST height    AVL height" << endl;
    cout << "Ascending (1.." << r.n << ")";
    cout << "           " << r.bstAscending << "             " << r.avlAscending << endl;
    cout << "Mixed (shuffled)          " << r.bstMixed << "             " << r.avlMixed << endl;
    cout << "Smallest possible height for " << r.n << " keys: " << r.minimumPossible << endl;

    cout << "\nWhat this shows:" << endl;
    cout << "- Ascending keys make every new key go to the right of the BST, so the tree" << endl;
    cout << "  becomes a chain: its height equals the number of keys (" << r.bstAscending << ")." << endl;
    cout << "  A search may then have to look at every key, which is O(n)." << endl;
    cout << "- The AVL tree rotates whenever a node becomes unbalanced, so its height stays" << endl;
    cout << "  close to the minimum (" << r.avlAscending << "). A search is O(log n)." << endl;
    cout << "- With mixed order the plain BST is lucky and the heights are much closer." << endl;
    cout << "  Document IDs are usually created in ascending order, which is why the" << endl;
    cout << "  project uses an AVL tree for the title index." << endl;
}
