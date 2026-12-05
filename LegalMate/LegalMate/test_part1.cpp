// Standalone tests for Part 1: DocumentManager + BST.
// Run through test_main.cpp (see test_main.cpp for the build command).
#include <iostream>
#include <string>
#include <sstream>
#include "DocumentManager.h"
#include "BST.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const string& name)
{
    if (condition) { passed++; cout << "[PASS] " << name << endl; }
    else           { failed++; cout << "[FAIL] " << name << endl; }
}

static Document makeDoc(int id, const string& title, const string& category)
{
    Document d;
    d.id = id;
    d.title = title;
    d.category = category;
    d.description = "Sample description";
    d.content = "Sample content";
    return d;
}

static string inorderToString(const BST<int>& tree)
{
    ostringstream out;
    tree.inorder(out);
    return out.str();
}

static void testRepository()
{
    cout << "\n--- Repository tests ---" << endl;
    DocumentManager repo;

    check(repo.getCount() == 0, "starts empty");
    check(repo.findById(101) == nullptr, "find in empty repo returns nullptr");

    check(repo.addDocument(makeDoc(101, "Property Ownership Act", "Property Law")), "add 101");
    check(repo.addDocument(makeDoc(102, "Employment Rights Act", "Employment Law")), "add 102");
    check(repo.getCount() == 2, "count is 2");

    check(!repo.addDocument(makeDoc(101, "Another", "Law")), "duplicate ID rejected");
    check(!repo.addDocument(makeDoc(103, "", "Law")), "empty title rejected");
    check(!repo.addDocument(makeDoc(104, "Title", "")), "empty category rejected");
    check(!repo.addDocument(makeDoc(0, "Title", "Law")), "ID 0 rejected");
    check(!repo.addDocument(makeDoc(-5, "Title", "Law")), "negative ID rejected");
    check(repo.getCount() == 2, "count unchanged after rejected adds");

    Document* found = repo.findById(102);
    check(found != nullptr && found->title == "Employment Rights Act", "find 102 returns right record");
    check(repo.findById(999) == nullptr, "missing ID returns nullptr");
    check(repo.isDuplicateId(101) && !repo.isDuplicateId(999), "isDuplicateId works");

    // Force the array to grow (INITIAL_CAPACITY is 10).
    for (int id = 200; id < 230; id++)
    {
        repo.addDocument(makeDoc(id, "Doc " + to_string(id), "Test Law"));
    }
    check(repo.getCount() == 32, "count correct after growing");
    check(repo.findById(101) != nullptr && repo.findById(229) != nullptr, "records survive growth");
    check(repo.findById(150) == nullptr, "no phantom records after growth");

    check(repo.deleteRecord(101), "delete first record");
    check(repo.findById(101) == nullptr, "deleted record is gone");
    check(repo.findById(102) != nullptr, "neighbour survives delete");
    check(repo.deleteRecord(229), "delete last record");
    check(!repo.deleteRecord(999), "delete missing ID returns false");
    check(repo.getCount() == 30, "count correct after deletes");
    check(repo.getAt(-1) == nullptr && repo.getAt(30) == nullptr, "getAt out of range is nullptr");
    check(repo.getAt(0) != nullptr, "getAt(0) is valid");

    cout << "\n(displayAll on a small repo)" << endl;
    DocumentManager small;
    small.displayAll();
    small.addDocument(makeDoc(1, "Only Doc", "Misc Law"));
    small.displayAll();
}

static void testBSTBasic()
{
    cout << "\n--- BST basic tests ---" << endl;
    BST<int> tree;
    check(tree.isEmpty() && tree.height() == 0 && tree.size() == 0, "empty tree: height 0, size 0");
    check(!tree.search(5), "search empty tree");
    check(!tree.remove(5), "remove from empty tree");

    int keys[] = {50, 30, 70, 20, 40, 60, 80};
    for (int i = 0; i < 7; i++) tree.insert(keys[i]);

    check(tree.size() == 7, "size is 7");
    check(inorderToString(tree) == "20 30 40 50 60 70 80 ", "inorder is ascending");
    check(tree.height() == 3, "balanced 7 nodes has height 3");
    check(tree.search(60) && tree.search(50) && tree.search(80), "existing IDs found");
    check(!tree.search(65) && !tree.search(0), "missing IDs not found");
    check(!tree.insert(40), "duplicate insert rejected");
    check(tree.size() == 7, "size unchanged after duplicate");

    ostringstream pre, post;
    tree.preorder(pre);
    tree.postorder(post);
    check(pre.str() == "50 30 20 40 70 60 80 ", "preorder correct");
    check(post.str() == "20 40 30 60 80 70 50 ", "postorder correct");

    int arr[10];
    int n = tree.fillInorder(arr, 10);
    check(n == 7 && arr[0] == 20 && arr[6] == 80, "fillInorder correct");
    check(tree.fillInorder(arr, 3) == 3, "fillInorder respects maxSize");
}

static void testBSTDelete()
{
    cout << "\n--- BST delete tests ---" << endl;
    BST<int> tree;
    int keys[] = {50, 30, 70, 20, 40, 60, 80, 65};
    for (int i = 0; i < 8; i++) tree.insert(keys[i]);

    check(tree.remove(20), "delete leaf (20)");
    check(inorderToString(tree) == "30 40 50 60 65 70 80 ", "tree correct after leaf delete");

    check(tree.remove(60), "delete node with one child (60)");
    check(inorderToString(tree) == "30 40 50 65 70 80 ", "tree correct after one-child delete");

    check(tree.remove(70), "delete node with two children (70)");
    check(inorderToString(tree) == "30 40 50 65 80 ", "tree correct after two-child delete");

    check(tree.remove(50), "delete root");
    check(inorderToString(tree) == "30 40 65 80 ", "tree correct after root delete");
    check(!tree.search(50), "deleted root no longer found");

    check(!tree.remove(999), "delete nonexistent returns false");
    check(tree.size() == 4, "size is 4 after deletes");

    tree.remove(30); tree.remove(40); tree.remove(65); tree.remove(80);
    check(tree.isEmpty() && tree.size() == 0 && tree.height() == 0, "tree empty after deleting everything");

    tree.insert(7);
    check(tree.search(7) && tree.size() == 1, "tree reusable after emptying");
}

static void testBSTSkewed()
{
    cout << "\n--- BST skewed test ---" << endl;
    BST<int> tree;
    for (int id = 101; id <= 110; id++) tree.insert(id);
    check(tree.height() == 10, "ascending 101..110 gives height 10 (chain)");

    BST<string> names;
    names.insert("charlie"); names.insert("alpha"); names.insert("bravo");
    ostringstream out;
    names.inorder(out);
    check(out.str() == "alpha bravo charlie ", "BST<string> works (needed for the demo)");
    check(names.height() == 3, "BST<string> height correct");
}

int runPart1Tests()
{
    testRepository();
    testBSTBasic();
    testBSTDelete();
    testBSTSkewed();

    cout << "\n=============================" << endl;
    cout << "Passed: " << passed << "   Failed: " << failed << endl;
    return failed;
}
