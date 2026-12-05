// Tests for Part 2: AVL tree (and BST vs AVL height comparison numbers).
#include <iostream>
#include <string>
#include <sstream>
#include "AVL.h"
#include "BST.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const string& name)
{
    if (condition) { passed++; cout << "[PASS] " << name << endl; }
    else           { failed++; cout << "[FAIL] " << name << endl; }
}

static string preorderOf(const AVL<string>& tree)
{
    ostringstream out;
    tree.preorder(out);
    return out.str();
}

static string inorderOf(const AVL<string>& tree)
{
    ostringstream out;
    tree.inorder(out);
    return out.str();
}

static void testNormalize()
{
    cout << "\n--- normalizeTitle tests ---" << endl;
    check(normalizeTitle("") == "", "empty string stays empty");
    check(normalizeTitle("   ") == "", "only spaces becomes empty");
    check(normalizeTitle("A") == "a", "single letter lowercased");
    check(normalizeTitle("  Hello   World  ") == "hello world", "trim and collapse spaces");
    check(normalizeTitle("Property Ownership ACT") == "property ownership act", "mixed case lowercased");
    check(normalizeTitle("Tab\tSeparated") == "tab separated", "tab treated as space");
}

static void testEmptyAndDuplicates()
{
    cout << "\n--- AVL empty and duplicate tests ---" << endl;
    AVL<string> tree;
    int id = -1;
    check(tree.isEmpty() && tree.height() == 0 && tree.size() == 0, "empty: height 0, size 0");
    check(tree.isValid(), "empty tree is valid");
    check(!tree.search("x", id), "search empty tree");
    check(!tree.remove("x"), "remove from empty tree");

    check(tree.insert("alpha", 1), "insert alpha");
    check(!tree.insert("alpha", 2), "duplicate key rejected");
    check(tree.size() == 1, "size unchanged after duplicate");
    check(tree.search("alpha", id) && id == 1, "original ID kept after duplicate attempt");
    check(tree.height() == 1, "single node has height 1");
}

static void testRotations()
{
    cout << "\n--- AVL rotation tests ---" << endl;

    AVL<string> ll;                       // LL: descending -> right rotation
    ll.insert("c", 3); ll.insert("b", 2); ll.insert("a", 1);
    check(preorderOf(ll) == "b a c ", "LL case: b becomes root");
    check(ll.height() == 2 && ll.isValid(), "LL case: height 2, valid");

    AVL<string> rr;                       // RR: ascending -> left rotation
    rr.insert("a", 1); rr.insert("b", 2); rr.insert("c", 3);
    check(preorderOf(rr) == "b a c ", "RR case: b becomes root");
    check(rr.height() == 2 && rr.isValid(), "RR case: height 2, valid");

    AVL<string> lr;                       // LR: double rotation
    lr.insert("c", 3); lr.insert("a", 1); lr.insert("b", 2);
    check(preorderOf(lr) == "b a c ", "LR case: b becomes root");
    check(lr.height() == 2 && lr.isValid(), "LR case: height 2, valid");

    AVL<string> rl;                       // RL: double rotation
    rl.insert("a", 1); rl.insert("c", 3); rl.insert("b", 2);
    check(preorderOf(rl) == "b a c ", "RL case: b becomes root");
    check(rl.height() == 2 && rl.isValid(), "RL case: height 2, valid");

    check(inorderOf(ll) == "a b c " && inorderOf(lr) == "a b c ", "inorder is alphabetical after rotations");
}

static void testSearchAndNormalizedTitles()
{
    cout << "\n--- AVL search and title tests ---" << endl;
    AVL<string> tree;
    tree.insert(normalizeTitle("Property Ownership Act"), 101);
    tree.insert(normalizeTitle("Employment Rights Act"), 102);
    tree.insert(normalizeTitle("Family Protection Act"), 103);
    tree.insert(normalizeTitle("Land Dispute Case"), 104);

    int id = 0;
    check(tree.search(normalizeTitle("  PROPERTY ownership   act "), id) && id == 101,
          "case-insensitive, space-insensitive search");
    check(tree.search(normalizeTitle("family protection act"), id) && id == 103, "find 103");
    check(!tree.search(normalizeTitle("Tenant Rights Guide"), id), "missing title not found");
    check(!tree.insert(normalizeTitle("LAND   dispute CASE"), 999), "same normalized title rejected");
    check(tree.contains("employment rights act"), "contains works");

    int ids[10];
    int n = tree.fillInorderIds(ids, 10);
    // alphabetical: employment(102), family(103), land(104), property(101)
    check(n == 4 && ids[0] == 102 && ids[1] == 103 && ids[2] == 104 && ids[3] == 101,
          "fillInorderIds gives IDs in alphabetical title order");
    check(tree.fillInorderIds(ids, 2) == 2, "fillInorderIds respects maxSize");
}

static void testDelete()
{
    cout << "\n--- AVL delete tests ---" << endl;
    AVL<int> tree;
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 65};
    for (int i = 0; i < 8; i++) tree.insert(keys[i], keys[i] + 1000);
    check(tree.isValid() && tree.size() == 8, "tree valid after inserts");

    check(tree.remove(20), "delete leaf");
    check(tree.isValid() && tree.size() == 7, "valid after leaf delete");
    check(tree.remove(60), "delete node with one child");
    check(tree.isValid() && tree.size() == 6, "valid after one-child delete");
    check(tree.remove(70), "delete node with two children");
    check(tree.isValid() && tree.size() == 5, "valid after two-child delete");
    check(tree.remove(50), "delete root");
    check(tree.isValid() && tree.size() == 4, "valid after root delete");
    check(!tree.remove(999), "delete nonexistent returns false");
    check(tree.size() == 4 && tree.isValid(), "unchanged after failed delete");

    int id = 0;
    check(!tree.search(50, id) && tree.search(65, id) && id == 1065, "search after deletes");

    // Deletion that forces a rotation: 2,1,3,4 then remove 1 -> RR imbalance at 2.
    AVL<string> rot;
    rot.insert("2", 2); rot.insert("1", 1); rot.insert("3", 3); rot.insert("4", 4);
    check(rot.remove("1"), "delete that triggers rotation");
    check(preorderOf(rot) == "3 2 4 " && rot.isValid(), "rotation after delete: 3 is root");

    tree.remove(30); tree.remove(40); tree.remove(65); tree.remove(80);
    check(tree.isEmpty() && tree.height() == 0 && tree.isValid(), "empty after deleting everything");
    tree.insert(5, 5);
    check(tree.contains(5) && tree.size() == 1, "tree reusable after emptying");
}

static void testHeightComparison()
{
    cout << "\n--- BST vs AVL height comparison ---" << endl;
    int sizes[] = {8, 30, 40};
    int expectedAvl[] = {4, 5, 6};

    for (int s = 0; s < 3; s++)
    {
        int n = sizes[s];
        BST<int> bst;
        AVL<int> avl;
        for (int key = 1; key <= n; key++)
        {
            bst.insert(key);
            avl.insert(key, key);
        }
        cout << "  ascending " << n << " keys: BST height " << bst.height()
             << ", AVL height " << avl.height() << endl;
        check(bst.height() == n, "ascending " + to_string(n) + ": BST height equals N");
        check(avl.height() == expectedAvl[s], "ascending " + to_string(n) + ": AVL height as expected");
        check(avl.isValid(), "ascending " + to_string(n) + ": AVL valid");
    }

    // Descending order is also worst case for a plain BST.
    BST<int> bst;
    AVL<int> avl;
    for (int key = 30; key >= 1; key--)
    {
        bst.insert(key);
        avl.insert(key, key);
    }
    check(bst.height() == 30 && avl.height() == 5, "descending 30 keys: BST 30, AVL 5");

    // Mixed order: heights should be much closer.
    BST<int> mixedBst;
    AVL<int> mixedAvl;
    unsigned int state = 2024;
    int inserted = 0;
    bool seen[1000] = {false};
    while (inserted < 30)
    {
        state = state * 1103515245u + 12345u;
        int key = static_cast<int>((state >> 8) % 1000);
        if (!seen[key])
        {
            seen[key] = true;
            mixedBst.insert(key);
            mixedAvl.insert(key, key);
            inserted++;
        }
    }
    cout << "  mixed 30 keys: BST height " << mixedBst.height()
         << ", AVL height " << mixedAvl.height() << endl;
    check(mixedAvl.height() <= mixedBst.height(), "mixed order: AVL is never taller than BST");
    check(mixedBst.height() < 30, "mixed order: BST is not a chain");
}

static void testStress()
{
    cout << "\n--- AVL stress test (random inserts and deletes) ---" << endl;
    AVL<int> tree;
    bool present[1000] = {false};
    int keys[300];
    int inserted = 0;
    unsigned int state = 12345;
    bool allGood = true;

    while (inserted < 300)
    {
        state = state * 1103515245u + 12345u;
        int key = static_cast<int>((state >> 8) % 1000);
        if (!present[key])
        {
            present[key] = true;
            keys[inserted] = key;
            inserted++;
            if (!tree.insert(key, key + 1000)) allGood = false;
        }
        else
        {
            if (tree.insert(key, 0)) allGood = false;      // duplicate must be rejected
        }
        if (!tree.isValid()) allGood = false;
    }
    check(allGood, "300 random inserts: always valid, duplicates rejected");
    check(tree.size() == 300, "size is 300");
    check(tree.height() <= 11, "height stays small (<= 11 for 300 nodes)");

    static int ids[300];
    int n = tree.fillInorderIds(ids, 300);
    bool ascending = (n == 300);
    for (int i = 1; i < n; i++)
    {
        if (ids[i] <= ids[i - 1]) ascending = false;
    }
    check(ascending, "inorder IDs strictly ascending");

    bool deleteGood = true;
    for (int i = 0; i < 300; i++)
    {
        int id = 0;
        if (!tree.remove(keys[i])) deleteGood = false;
        if (tree.search(keys[i], id)) deleteGood = false;
        if (tree.size() != 299 - i) deleteGood = false;
        if (!tree.isValid()) deleteGood = false;
    }
    check(deleteGood, "300 random deletes: always valid");
    check(tree.isEmpty(), "empty after deleting all");

    // Ascending inserts then ascending deletes (many rotations on delete).
    AVL<int> chain;
    for (int key = 1; key <= 100; key++) chain.insert(key, key);
    check(chain.height() == 7 && chain.isValid(), "ascending 100: height 7");
    bool chainGood = true;
    for (int key = 1; key <= 50; key++)
    {
        if (!chain.remove(key) || !chain.isValid()) chainGood = false;
    }
    check(chainGood && chain.size() == 50, "ascending deletes keep tree valid");
}

int runPart2Tests()
{
    testNormalize();
    testEmptyAndDuplicates();
    testRotations();
    testSearchAndNormalizedTitles();
    testDelete();
    testHeightComparison();
    testStress();

    cout << "\nPart 2 -> Passed: " << passed << "   Failed: " << failed << endl;
    return failed;
}
