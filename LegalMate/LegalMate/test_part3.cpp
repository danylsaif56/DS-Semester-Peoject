// Tests for Part 3: TreeComparison, DataLoader and SystemManager (integration).
// These need the partner modules (LinkedList, IdList, HashTable, Graph).
#include <iostream>
#include <string>
#include <fstream>
#include <cstdio>
#include "SystemManager.h"
#include "DataLoader.h"
#include "TreeComparison.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const string& name)
{
    if (condition) { passed++; cout << "[PASS] " << name << endl; }
    else           { failed++; cout << "[FAIL] " << name << endl; }
}

static bool contains(const int* ids, int count, int id)
{
    for (int i = 0; i < count; i++) if (ids[i] == id) return true;
    return false;
}

static bool consistent(SystemManager& system)
{
    string report;
    bool ok = system.verifyConsistency(report);
    if (!ok) cout << report;
    return ok;
}

static const char* SAMPLE_FILE = "legalmate_test_sample.tmp";

static void writeFile(const string& name, const string& text)
{
    ofstream out(name.c_str(), ios::binary);
    out << text;
}

static void writeSampleFile()
{
    writeFile(SAMPLE_FILE,
        "101|Property Ownership Act|Property Law|Rules about owning property.|Sample text.|property,ownership,land,rights\n"
        "102|Employment Rights Act|Employment Law|Basic rights of employees.|Sample text.|employment,worker,salary,rights\n"
        "103|Family Protection Act|Family Law|Protection for family members.|Sample text.|family,protection,marriage\n"
        "104|Land Dispute Case|Property Law|A land boundary dispute.|Sample text.|property,land,dispute,ownership\n"
        "105|Workers Compensation Act|Employment Law|Compensation for injured workers.|Sample text.|worker,employment,compensation\n"
        "106|Tenant Rights Guide|Property Law|A guide for tenants.|Sample text.|tenant,property,rent,rights\n"
        "107|Family Inheritance Rules|Family Law|How property is inherited.|Sample text.|family,inheritance,property\n"
        "108|Workplace Safety Rules|Employment Law|Safety duties of employers.|Sample text.|worker,safety,workplace\n");
}

static void testComparison()
{
    cout << "\n--- compareTrees tests ---" << endl;
    ComparisonResult r8 = compareTrees(8);
    check(r8.n == 8 && r8.bstAscending == 8 && r8.avlAscending == 4, "8 keys: BST 8, AVL 4");
    check(r8.minimumPossible == 4, "8 keys: minimum possible height 4");
    ComparisonResult r30 = compareTrees(30);
    check(r30.bstAscending == 30 && r30.avlAscending == 5, "30 keys: BST 30, AVL 5");
    ComparisonResult r40 = compareTrees(40);
    check(r40.bstAscending == 40 && r40.avlAscending == 6 && r40.minimumPossible == 6, "40 keys: BST 40, AVL 6");
    check(r40.avlMixed <= r40.bstMixed && r40.avlMixed >= r40.minimumPossible, "mixed order: AVL between minimum and BST");
    check(r40.bstMixed < 40, "mixed order: BST is not a chain");
    check(compareTrees(0).n == 0 && compareTrees(-3).bstAscending == 0, "zero or negative N is handled");
    check(compareTrees(1).bstAscending == 1 && compareTrees(1).avlAscending == 1, "single key has height 1");
    printTreeComparison(8);
    printTreeComparison(0);
}

static void testLoadAndSearch()
{
    cout << "\n--- loader and search tests ---" << endl;
    writeSampleFile();
    SystemManager system;
    LoadResult r = loadDocumentsFromFile(SAMPLE_FILE, system);
    check(r.fileOpened && r.linesRead == 8 && r.loaded == 8 && r.rejected == 0 && r.skipped == 0,
          "sample file: 8 loaded, 0 rejected");
    check(system.getDocumentCount() == 8, "repository has 8 documents");
    check(consistent(system), "consistent after loading");

    int ids[MAX_RESULTS];
    int weights[MAX_RESULTS];

    int n = system.searchKeyword("property", ids, MAX_RESULTS);
    check(n == 4 && contains(ids, n, 101) && contains(ids, n, 104) && contains(ids, n, 106) && contains(ids, n, 107),
          "keyword 'property' finds 101, 104, 106, 107");
    check(system.searchKeyword("  PROPERTY ", ids, MAX_RESULTS) == 4, "keyword search ignores case and spaces");
    check(system.searchKeyword("nonexistent", ids, MAX_RESULTS) == 0, "missing keyword finds nothing");
    check(system.searchKeyword("", ids, MAX_RESULTS) == 0, "empty keyword finds nothing");
    check(system.searchKeyword("property", ids, 2) == 2, "keyword search respects maxResults");

    const Document* d = system.findDocumentById(103);
    check(d != nullptr && d->title == "Family Protection Act", "find by ID 103 (BST)");
    check(system.findDocumentById(999) == nullptr, "missing ID not found");
    d = system.findDocumentByTitle("  family PROTECTION act ");
    check(d != nullptr && d->id == 103, "find by title, any case (AVL)");
    check(system.findDocumentByTitle("No Such Title") == nullptr, "missing title not found");

    n = system.getCategoryDocuments("PROPERTY law", ids, MAX_RESULTS);
    check(n == 3 && contains(ids, n, 101) && contains(ids, n, 104) && contains(ids, n, 106), "category 'property law' has 101,104,106");
    string names[20];
    check(system.getCategories(names, 20) == 3, "three distinct categories");

    // Graph: exactly the three edges from the guide (section 2.4).
    n = system.getRelated(101, ids, weights, MAX_RESULTS);
    check(n == 2 && ids[0] == 104 && weights[0] == 3 && ids[1] == 106 && weights[1] == 2,
          "101 -> 104 (3 tags), then 106 (2 tags)");
    n = system.getRelated(102, ids, weights, MAX_RESULTS);
    check(n == 1 && ids[0] == 105 && weights[0] == 2, "102 -> 105 (2 tags)");
    check(system.getRelated(103, ids, weights, MAX_RESULTS) == 0, "103 has no related documents");
    check(system.getRelated(107, ids, weights, MAX_RESULTS) == 0, "107 has no related documents");
    check(system.getRelated(108, ids, weights, MAX_RESULTS) == 0, "108 has no related documents");
    check(system.getRelated(999, ids, weights, MAX_RESULTS) == 0, "unknown ID has no related documents");
    check(system.sharedTagsText(101, 104) == "property, ownership, land", "shared tag names for 101 and 104");

    // History
    system.recordSearch("property");
    system.recordSearch("PROPERTY ");
    check(system.getHistoryCount() == 1, "repeated search stored once");
    for (int i = 0; i < 15; i++) system.recordSearch("term" + to_string(i));
    check(system.getHistoryCount() == MAX_HISTORY, "history keeps only the newest 10");
    system.printSearchHistory();

    system.displayAllDocuments();
    system.printHashStatistics();
    remove(SAMPLE_FILE);
}

static void testAddValidation()
{
    cout << "\n--- add validation tests ---" << endl;
    writeSampleFile();
    SystemManager system;
    loadDocumentsFromFile(SAMPLE_FILE, system);
    remove(SAMPLE_FILE);

    check(!system.addDocumentToSystem(101, "Another Title", "Law", "d", "c", "tag"), "duplicate ID rejected");
    check(system.getLastError().find("Duplicate") != string::npos, "duplicate ID error message");
    check(!system.addDocumentToSystem(110, "  LAND dispute   CASE ", "Law", "d", "c", "tag"), "duplicate title (other case) rejected");
    check(!system.addDocumentToSystem(110, "", "Law", "d", "c", "tag"), "empty title rejected");
    check(!system.addDocumentToSystem(110, "T", "", "d", "c", "tag"), "empty category rejected");
    check(!system.addDocumentToSystem(110, "T", "Law", "", "c", "tag"), "empty description rejected");
    check(!system.addDocumentToSystem(110, "T", "Law", "d", "", "tag"), "empty content rejected");
    check(!system.addDocumentToSystem(110, "T", "Law", "d", "c", " , ,, "), "no tags rejected");
    check(!system.addDocumentToSystem(0, "T", "Law", "d", "c", "tag"), "ID 0 rejected");
    check(!system.addDocumentToSystem(-4, "T", "Law", "d", "c", "tag"), "negative ID rejected");
    check(system.getDocumentCount() == 8 && consistent(system), "rejected adds change nothing");

    check(system.addDocumentToSystem(109, "Test Document", "Property Law", "desc", "content",
                                     "Property , property,,LAND , tenant"), "valid add with messy tags");
    const Document* d = system.getDocument(109);
    int tagCount = 0;
    for (const TagNode* t = d->tags; t != nullptr; t = t->next) tagCount++;
    check(d != nullptr && tagCount == 3, "duplicate tags removed (property, land, tenant)");

    int ids[MAX_RESULTS], weights[MAX_RESULTS];
    check(system.getRelated(109, ids, weights, MAX_RESULTS) == 3, "109 connects to 101, 104, 106");
    check(system.getRelated(104, ids, weights, MAX_RESULTS) == 2, "104 gained an edge to 109");
    check(system.getDocumentCount() == 9 && consistent(system), "consistent after valid add");

    // Grow the repository well past its first capacity.
    bool allAdded = true;
    for (int i = 0; i < 40; i++)
    {
        string title = "Bulk Document " + to_string(i);
        string tags = (i % 2 == 0) ? "bulk,even,property" : "bulk,odd,land";
        if (!system.addDocumentToSystem(300 + i, title, "Bulk Law", "d", "c", tags)) allAdded = false;
    }
    check(allAdded && system.getDocumentCount() == 49, "40 more documents added");
    check(consistent(system), "consistent after bulk add");
    check(system.findDocumentByTitle("bulk document 39") != nullptr, "bulk title found in AVL");
}

static void testDelete()
{
    cout << "\n--- delete tests ---" << endl;
    writeSampleFile();
    SystemManager system;
    loadDocumentsFromFile(SAMPLE_FILE, system);
    remove(SAMPLE_FILE);

    int ids[MAX_RESULTS], weights[MAX_RESULTS];

    check(!system.deleteDocumentFromSystem(999), "delete nonexistent ID returns false");
    check(system.getDocumentCount() == 8 && consistent(system), "nothing changed by failed delete");

    check(system.deleteDocumentFromSystem(101), "delete 101 (shares tags and edges)");
    check(system.findDocumentById(101) == nullptr, "101 gone from BST/repository");
    check(system.findDocumentByTitle("property ownership act") == nullptr, "101 gone from AVL tree");
    int n = system.searchKeyword("property", ids, MAX_RESULTS);
    check(n == 3 && !contains(ids, n, 101), "101 gone from keyword 'property'");
    check(system.searchKeyword("ownership", ids, MAX_RESULTS) == 1, "'ownership' still has 104");
    check(system.getRelated(104, ids, weights, MAX_RESULTS) == 0, "104 lost its edge to 101");
    check(system.getRelated(106, ids, weights, MAX_RESULTS) == 0, "106 lost its edge to 101");
    check(system.searchKeyword("rights", ids, MAX_RESULTS) == 2, "'rights' now has 102 and 106");
    check(consistent(system), "consistent after deleting 101");

    // Category disappears with its last document.
    check(system.deleteDocumentFromSystem(103), "delete 103");
    check(system.getCategoryDocuments("family law", ids, MAX_RESULTS) == 1, "family law has 1 document left");
    check(system.deleteDocumentFromSystem(107), "delete 107");
    check(system.getCategoryDocuments("family law", ids, MAX_RESULTS) == 0, "family law entry removed");
    string names[20];
    check(system.getCategories(names, 20) == 2, "two categories left");
    check(system.searchKeyword("inheritance", ids, MAX_RESULTS) == 0, "keyword entry removed with last document");
    check(consistent(system), "consistent after deleting the whole category");

    check(system.deleteDocumentFromSystem(104), "delete 104");
    check(system.deleteDocumentFromSystem(106), "delete 106");
    check(system.deleteDocumentFromSystem(102), "delete 102");
    check(system.deleteDocumentFromSystem(105), "delete 105");
    check(system.deleteDocumentFromSystem(108), "delete 108");
    check(system.getDocumentCount() == 0 && consistent(system), "everything deleted, still consistent");

    check(system.addDocumentToSystem(1, "Fresh Start", "Misc Law", "d", "c", "new,start"), "system reusable after emptying");
    check(consistent(system), "consistent after re-adding");
}

static void testLoaderBadLines()
{
    cout << "\n--- loader bad-line tests ---" << endl;
    SystemManager system;

    check(!loadDocumentsFromFile("this_file_does_not_exist.txt", system).fileOpened, "missing file reported");

    string text;
    text += "# a comment\r\n";
    text += "201|Doc One|Cat A|desc|content|alpha,beta\r\n";
    text += "201|Dup Id|Cat A|desc|content|alpha,beta\r\n";               // duplicate ID
    text += "\r\n";                                                        // blank line
    text += "202|Doc Two|Cat A|desc|content\r\n";                          // missing field
    text += "abc|Doc Three|Cat A|d|c|alpha\r\n";                           // bad ID
    text += "203|Doc Four|Cat B|d|c|\r\n";                                 // no tags
    text += "204|Doc Five|Cat B|d|c|alpha,beta,gamma|extra\r\n";           // too many fields
    text += "205|Doc Six|Cat B|d|c|beta,gamma\r\n";                        // good, with CRLF
    writeFile("legalmate_bad.tmp", text);

    LoadResult r = loadDocumentsFromFile("legalmate_bad.tmp", system);
    check(r.fileOpened && r.linesRead == 9, "all 9 lines read");
    check(r.loaded == 2 && r.rejected == 5 && r.skipped == 2, "2 loaded, 5 rejected, 2 skipped");
    check(system.getDocumentCount() == 2 && consistent(system), "only valid lines stored, consistent");
    check(system.findDocumentById(205) != nullptr, "CRLF line loaded correctly");
    remove("legalmate_bad.tmp");

    // A UTF-8 byte-order mark at the start of the file must not break line 1.
    SystemManager other;
    writeFile("legalmate_bom.tmp", "\xEF\xBB\xBF" "301|Bom Doc|Cat A|d|c|alpha,beta\n");
    LoadResult b = loadDocumentsFromFile("legalmate_bom.tmp", other);
    check(b.loaded == 1 && b.rejected == 0, "file with BOM loads its first line");
    remove("legalmate_bom.tmp");
}

int runPart3Tests()
{
    testComparison();
    testLoadAndSearch();
    testAddValidation();
    testDelete();
    testLoaderBadLines();

    cout << "\nPart 3 -> Passed: " << passed << "   Failed: " << failed << endl;
    return failed;
}
