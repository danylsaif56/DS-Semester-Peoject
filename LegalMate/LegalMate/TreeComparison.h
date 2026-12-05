#ifndef TREECOMPARISON_H
#define TREECOMPARISON_H

// Builds a temporary plain BST and a temporary AVL tree from the SAME keys
// and compares their heights. These trees are separate from the real indexes.
struct ComparisonResult
{
    int n;                // how many keys were inserted
    int bstAscending;     // BST height, keys 1..n in ascending order
    int avlAscending;     // AVL height, same keys
    int bstMixed;         // BST height, same keys in a fixed shuffled order
    int avlMixed;         // AVL height, same keys in the same shuffled order
    int minimumPossible;  // smallest height any binary tree with n nodes can have
};

ComparisonResult compareTrees(int n);   // no printing, easy to test
void printTreeComparison(int n);        // prints the table and the explanation

#endif
