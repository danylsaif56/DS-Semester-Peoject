// Tests for Daniyal's modules: LinkedList (tags), IdList, HashTable and Graph.
// Run through test_main.cpp.
#include <iostream>
#include <string>
#include "LinkedList.h"
#include "IdList.h"
#include "HashTable.h"
#include "Graph.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const string& name)
{
    if (condition) { passed++; cout << "[PASS] " << name << endl; }
    else           { failed++; cout << "[FAIL] " << name << endl; }
}

static string tagsToString(const TagNode* head)
{
    string s;
    for (const TagNode* n = head; n != nullptr; n = n->next)
    {
        if (!s.empty()) s += ",";
        s += n->tag;
    }
    return s;
}

static string idsToString(const IdList* list)
{
    if (list == nullptr) return "null";
    string s;
    for (int i = 0; i < list->size(); i++)
    {
        if (i > 0) s += ",";
        s += to_string(list->getAt(i));
    }
    return s;
}

static string intsToString(const int* a, int n)
{
    string s;
    for (int i = 0; i < n; i++)
    {
        if (i > 0) s += ",";
        s += to_string(a[i]);
    }
    return s;
}

// ------------------------------------------------------------ linked list
static void testLinkedList()
{
    cout << "\n--- LinkedList (tags) tests ---" << endl;
    TagNode* head = nullptr;

    check(!searchTag(head, "x") && !removeTag(head, "x"), "empty list: search and remove fail safely");
    displayTags(head);

    check(insertTag(head, "property"), "insert first tag");
    check(insertTag(head, "  Ownership "), "insert normalizes case and spaces");
    check(insertTag(head, "land") && insertTag(head, "rights"), "insert more tags");
    check(tagsToString(head) == "property,ownership,land,rights", "tags keep insertion order");
    check(!insertTag(head, "PROPERTY"), "duplicate (other case) rejected");
    check(!insertTag(head, "   ") && !insertTag(head, ""), "empty tag rejected");
    check(tagsToString(head) == "property,ownership,land,rights", "list unchanged by rejected inserts");

    check(searchTag(head, "Land") && !searchTag(head, "tenant"), "search finds existing, not missing");
    displayTags(head);

    check(removeTag(head, "property"), "remove head");
    check(tagsToString(head) == "ownership,land,rights", "after removing head");
    check(removeTag(head, "land"), "remove middle");
    check(tagsToString(head) == "ownership,rights", "after removing middle");
    check(removeTag(head, "rights"), "remove last");
    check(tagsToString(head) == "ownership", "after removing last");
    check(!removeTag(head, "nonexistent"), "remove missing tag returns false");
    check(insertTag(head, "again") && tagsToString(head) == "ownership,again", "append works after removing last");
    check(removeTag(head, "ownership") && removeTag(head, "again") && head == nullptr, "removing every tag leaves nullptr");

    insertTag(head, "a"); insertTag(head, "b"); insertTag(head, "c");
    clearList(head);
    check(head == nullptr, "clearList empties the list");
    clearList(head);
    check(head == nullptr, "clearList on empty list is safe");
}

// ------------------------------------------------------------ id list
static void testIdList()
{
    cout << "\n--- IdList tests ---" << endl;
    IdList list;
    check(list.size() == 0 && !list.contains(1) && !list.remove(1) && list.getAt(0) == -1, "empty list behaves");

    check(list.insert(101) && list.insert(104) && list.insert(106), "insert three IDs");
    check(!list.insert(104), "duplicate ID rejected");
    check(list.size() == 3 && idsToString(&list) == "101,104,106", "insertion order kept");
    check(list.getAt(-1) == -1 && list.getAt(3) == -1, "getAt out of range gives -1");
    check(list.getAt(2) == 106 && list.getAt(0) == 101 && list.getAt(1) == 104, "getAt works in any order");

    check(list.remove(104), "remove middle");
    check(idsToString(&list) == "101,106" && list.size() == 2, "after removing middle");
    check(list.getAt(1) == 106, "getAt right after a removal");
    check(list.remove(106), "remove last");
    check(list.insert(200) && idsToString(&list) == "101,200", "insert after removing the last node");
    check(list.remove(101) && idsToString(&list) == "200", "remove head");
    check(!list.remove(999), "remove missing returns false");
    check(list.remove(200) && list.size() == 0 && list.insert(5) && list.getAt(0) == 5, "empty then reuse");

    for (int i = 0; i < 100; i++) list.insert(1000 + i);
    bool ok = true;
    for (int i = 0; i < list.size(); i++) if (list.getAt(i) != (i == 0 ? 5 : 999 + i)) ok = false;
    check(ok && list.size() == 101, "sequential getAt over 101 IDs");
    list.clear();
    check(list.size() == 0, "clear empties the list");
}

// ------------------------------------------------------------ hash table
static void testHashTable()
{
    cout << "\n--- HashTable tests ---" << endl;
    HashTable table;
    check(table.searchKeyword("property") == nullptr, "empty table: keyword not found");
    check(table.getEntryCount() == 0 && table.getBucketsUsed() == 0 && table.getLongestChain() == 0, "empty stats");

    check(table.insertKeyword("property", 101), "insert keyword for 101");
    check(table.insertKeyword("Property", 104) && table.insertKeyword(" PROPERTY ", 106) && table.insertKeyword("property", 107),
          "same keyword (any case) for 104, 106, 107");
    check(!table.insertKeyword("property", 101), "same ID twice under one keyword rejected");
    check(!table.insertKeyword("", 5) && !table.insertKeyword("   ", 5), "empty keyword rejected");
    check(table.getEntryCount() == 1, "one distinct keyword so far");

    const IdList* found = table.searchKeyword("PROPERTY");
    check(found != nullptr && found->size() == 4 && found->contains(101) && found->contains(104)
          && found->contains(106) && found->contains(107), "search finds all 4 IDs, ignoring case");
    check(table.searchKeyword("missing") == nullptr && table.searchKeyword("") == nullptr, "missing and empty keyword give nullptr");

    // Collision: find two different keywords that land in the same bucket.
    string first = "collide0", second;
    for (int i = 1; i < 5000 && second.empty(); i++)
    {
        string candidate = "collide" + to_string(i);
        if (table.bucketOf(candidate) == table.bucketOf(first)) second = candidate;
    }
    check(!second.empty(), "found two keywords with the same bucket");
    check(table.insertKeyword(first, 1) && table.insertKeyword(second, 2), "insert both colliding keywords");
    check(table.getLongestChain() >= 2, "longest chain shows the collision");
    check(idsToString(table.searchKeyword(first)) == "1" && idsToString(table.searchKeyword(second)) == "2",
          "both colliding keywords still found with the right IDs");
    check(table.removeDocumentFromKeyword(first, 1) && table.searchKeyword(first) == nullptr
          && idsToString(table.searchKeyword(second)) == "2", "removing one colliding keyword keeps the other");
    check(table.removeDocumentFromKeyword(second, 2) && table.searchKeyword(second) == nullptr, "removing the other one too");

    // Removal from a shared keyword.
    check(table.removeDocumentFromKeyword("property", 104), "remove one ID from a shared keyword");
    found = table.searchKeyword("property");
    check(found != nullptr && found->size() == 3 && !found->contains(104), "keyword still has the others");
    check(!table.removeDocumentFromKeyword("property", 104), "removing the same ID again fails");
    check(!table.removeDocumentFromKeyword("missing", 1), "removing from a missing keyword fails");
    table.removeDocumentFromKeyword("property", 101);
    table.removeDocumentFromKeyword("property", 106);
    check(table.searchKeyword("property") != nullptr, "keyword stays while one ID is left");
    check(table.removeDocumentFromKeyword("property", 107), "remove the last ID");
    check(table.searchKeyword("property") == nullptr && table.getEntryCount() == 0, "keyword entry disappears with its last ID");

    // Many keys: statistics must add up.
    const int KEYS = 120;
    for (int i = 0; i < KEYS; i++) table.insertKeyword("key" + to_string(i), i);
    check(table.getEntryCount() == KEYS, "120 distinct keys stored");
    bool allFound = true;
    for (int i = 0; i < KEYS; i++)
    {
        const IdList* l = table.searchKeyword("KEY" + to_string(i));
        if (l == nullptr || l->size() != 1 || l->getAt(0) != i) allFound = false;
    }
    check(allFound, "all 120 keys found again");
    check(table.getBucketsUsed() <= HASH_TABLE_SIZE && table.getBucketsUsed() > 0, "buckets used is within the table size");
    check(table.getLongestChain() >= KEYS / HASH_TABLE_SIZE, "longest chain is at least the average");
    check(table.getLoadFactor() > 2.2 && table.getLoadFactor() < 2.3, "load factor = 120 / 53");
    table.printStats();
    table.displayTable();
    for (int i = 0; i < KEYS; i++) table.removeDocumentFromKeyword("key" + to_string(i), i);
    check(table.getEntryCount() == 0 && table.getBucketsUsed() == 0, "table empty again after removing everything");
}

// ------------------------------------------------------------ graph
static void testGraph()
{
    cout << "\n--- Graph tests ---" << endl;
    Graph g;
    int ids[50], weights[50];

    check(g.vertexCount() == 0 && !g.hasVertex(101) && g.getRankedNeighbours(101, ids, weights, 50) == 0, "empty graph");
    for (int id = 101; id <= 108; id++) check(g.addVertex(id), "add vertex " + to_string(id));
    check(!g.addVertex(101), "duplicate vertex rejected");
    check(g.vertexCount() == 8 && g.hasVertex(105) && !g.hasVertex(999), "vertex count and lookup");

    check(g.addEdge(101, 104, 3) && g.addEdge(101, 106, 2) && g.addEdge(102, 105, 2), "the three edges of the sample data");
    check(!g.addEdge(104, 101, 3), "duplicate edge (reverse direction) rejected");
    check(!g.addEdge(101, 101, 2), "self-edge rejected");
    check(!g.addEdge(101, 999, 2) && !g.addEdge(999, 101, 2), "edge to an unknown vertex rejected");
    check(!g.addEdge(103, 107, 0), "weight below 1 rejected");
    check(g.edgeCount() == 3, "three edges");

    int n = g.getRankedNeighbours(101, ids, weights, 50);
    check(n == 2 && ids[0] == 104 && weights[0] == 3 && ids[1] == 106 && weights[1] == 2, "101 -> 104 (3), 106 (2)");
    n = g.getRankedNeighbours(104, ids, weights, 50);
    check(n == 1 && ids[0] == 101 && weights[0] == 3, "edge works in both directions");
    check(g.getRankedNeighbours(103, ids, weights, 50) == 0, "vertex without edges has no neighbours");
    check(g.getRankedNeighbours(999, ids, weights, 50) == 0, "unknown vertex has no neighbours");
    g.displayNeighbours(101);
    g.displayNeighbours(103);
    g.displayNeighbours(999);

    // Ranking: weight descending, ties by smaller ID, whatever the insertion order.
    Graph r;
    for (int id = 1; id <= 6; id++) r.addVertex(id);
    r.addEdge(1, 5, 2);
    r.addEdge(1, 3, 2);
    r.addEdge(1, 6, 4);
    r.addEdge(1, 2, 1);
    r.addEdge(1, 4, 2);
    n = r.getRankedNeighbours(1, ids, weights, 50);
    check(n == 5 && intsToString(ids, n) == "6,3,4,5,2" && intsToString(weights, n) == "4,2,2,2,1",
          "ranked by weight, ties by smaller ID");
    n = r.getRankedNeighbours(1, ids, weights, 3);
    check(n == 3 && intsToString(ids, n) == "6,3,4", "maxSize keeps the best three");
    check(r.getRankedNeighbours(1, ids, weights, 0) == 0, "maxSize 0 gives nothing");

    // Edge removal and vertex removal.
    check(g.removeEdge(101, 106) && g.getRankedNeighbours(101, ids, weights, 50) == 1 && g.getRankedNeighbours(106, ids, weights, 50) == 0,
          "removeEdge removes both directions");
    check(!g.removeEdge(101, 106) && !g.removeEdge(101, 999), "removing a missing edge fails");
    g.addEdge(101, 106, 2);
    check(g.removeVertex(101), "removeVertex 101");
    check(!g.hasVertex(101) && g.vertexCount() == 7, "vertex gone");
    check(g.getRankedNeighbours(104, ids, weights, 50) == 0 && g.getRankedNeighbours(106, ids, weights, 50) == 0,
          "no neighbour still points to 101");
    check(g.edgeCount() == 1 && !g.removeVertex(101), "only edge 102-105 left; removing again fails");
    check(g.addVertex(101) && g.getRankedNeighbours(101, ids, weights, 50) == 0, "a removed ID can be added again, with no old edges");

    // Traversals on a graph with a cycle:  1-2, 1-3, 2-4, 3-4, 4-5, plus 6 alone.
    Graph t;
    for (int id = 1; id <= 6; id++) t.addVertex(id);
    t.addEdge(1, 2, 1); t.addEdge(1, 3, 1); t.addEdge(2, 4, 1); t.addEdge(3, 4, 1); t.addEdge(4, 5, 1);
    int order[50];
    n = t.bfs(1, order, 50);
    check(n == 5 && intsToString(order, n) == "1,2,3,4,5", "BFS visits level by level, each vertex once (cycle safe)");
    n = t.dfs(1, order, 50);
    check(n == 5 && intsToString(order, n) == "1,2,4,3,5", "DFS goes deep first, each vertex once");
    check(t.bfs(6, order, 50) == 1 && order[0] == 6, "BFS from an isolated vertex visits only itself");
    check(t.bfs(999, order, 50) == 0 && t.dfs(999, order, 50) == 0, "traversal from an unknown vertex visits nothing");
    check(t.bfs(1, order, 2) == 2 && t.dfs(1, order, 2) == 2, "traversals respect maxSize");
    t.displayBfs(1);
    t.displayDfs(1);
    t.displayBfs(999);

    // Growth past the initial capacity.
    Graph big;
    bool ok = true;
    for (int id = 1; id <= 200; id++) if (!big.addVertex(id)) ok = false;
    for (int id = 1; id < 200; id++) if (!big.addEdge(id, id + 1, 1)) ok = false;
    check(ok && big.vertexCount() == 200 && big.edgeCount() == 199, "200 vertices in a chain");
    check(big.bfs(1, order, 50) == 50 && big.dfs(1, order, 50) == 50, "traversals work on a long chain");
    int* all = new int[200];
    check(big.bfs(1, all, 200) == 200 && big.dfs(1, all, 200) == 200, "all 200 vertices reachable (deep recursion is fine)");
    delete[] all;
    for (int id = 1; id <= 200; id++) big.removeVertex(id);
    check(big.vertexCount() == 0 && big.edgeCount() == 0, "everything removed");
}

int runPart4Tests()
{
    testLinkedList();
    testIdList();
    testHashTable();
    testGraph();

    cout << "\nPart 4 -> Passed: " << passed << "   Failed: " << failed << endl;
    return failed;
}
