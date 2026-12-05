#ifndef SYSTEMMANAGER_H
#define SYSTEMMANAGER_H

#include <string>
#include "Constants.h"
#include "Document.h"
#include "DocumentManager.h"
#include "BST.h"
#include "AVL.h"
#include "LinkedList.h"   // Daniyal: tags (TagNode, insertTag, ...)
#include "IdList.h"       // Daniyal: list of document IDs
#include "HashTable.h"    // Daniyal: keyword index and category index
#include "Graph.h"        // Daniyal: related documents

// Numbers shown by the hash-table statistics (menu option 12 and the web page).
struct HashStats
{
    int entries;        // distinct keys stored
    int bucketsUsed;    // buckets that hold at least one key
    int bucketCount;    // total buckets (HASH_TABLE_SIZE)
    int longestChain;   // most keys in one bucket
    double loadFactor;  // entries / bucketCount
};

const int MAX_RESULTS = 1000;   // size of the result buffers used by the menu
const int MAX_HISTORY = 10;     // how many recent searches are remembered

// The application layer. It owns the repository and ALL indexes and is the
// only class that talks to every data structure. Its job is to keep them
// synchronised: every add / delete goes through here.
//
//   repository  -> the one and only copy of each Document
//   idIndex     -> BST of document IDs
//   titleIndex  -> AVL tree: normalized title -> document ID
//   keywordIndex-> hash table: tag -> list of document IDs
//   categoryIndex-> hash table: normalized category -> list of document IDs
//   graph       -> related documents (edge weight = number of shared tags)
class SystemManager
{
private:
    DocumentManager repository;
    BST<int> idIndex;
    AVL<std::string> titleIndex;
    HashTable keywordIndex;
    HashTable categoryIndex;
    Graph graph;

    TagNode* searchHistory;   // recent keyword searches (a linked list)
    int historyCount;
    std::string lastError;

    bool purgeDocument(int id);
    static int countSharedTags(const TagNode* a, const TagNode* b);
    static int copyIds(const IdList* list, int* results, int maxResults);

public:
    SystemManager();
    ~SystemManager();
    SystemManager(const SystemManager&) = delete;
    SystemManager& operator=(const SystemManager&) = delete;

    // tagsCsv is a comma separated string such as "property, land, rights".
    // Returns false and sets getLastError() if anything is wrong; in that case
    // nothing is left behind in any structure.
    bool addDocumentToSystem(int id, const std::string& title, const std::string& category,
                             const std::string& description, const std::string& content,
                             const std::string& tagsCsv);

    bool deleteDocumentFromSystem(int id);

    // Lookups. The ID/title versions go through the BST / AVL tree first.
    const Document* findDocumentById(int id) const;
    const Document* findDocumentByTitle(const std::string& title) const;
    const Document* getDocument(int id) const;     // straight from the repository

    // Each returns how many IDs were copied into 'results'.
    int searchKeyword(const std::string& keyword, int* results, int maxResults) const;
    int getCategoryDocuments(const std::string& category, int* results, int maxResults) const;

    // Distinct category names (as first typed) found in the repository.
    int getCategories(std::string* names, int maxNames);

    // Neighbours of a document, highest shared-tag count first.
    int getRelated(int id, int* ids, int* weights, int maxResults) const;
    std::string sharedTagsText(int idA, int idB) const;   // "property, land, ownership"

    void recordSearch(const std::string& term);
    void printSearchHistory() const;
    int getHistoryCount() const;

    // Read-only information used by the web interface.
    const Document* getDocumentAt(int index);                  // nullptr if out of range
    int getSearchHistory(std::string* out, int maxItems) const; // oldest first
    HashStats getKeywordStats() const;
    HashStats getCategoryStats() const;
    int getEdgeCount() const;          // edges in the related-documents graph
    int getIdIndexHeight() const;      // height of the real BST (IDs)
    int getTitleIndexHeight() const;   // height of the real AVL tree (titles)

    void displayAllDocuments() const;
    void printHashStatistics() const;
    int getDocumentCount() const;

    // Checks that every structure agrees with the repository (both directions).
    // Returns true if consistent; otherwise 'report' lists the problems.
    bool verifyConsistency(std::string& report);

    const std::string& getLastError() const;
};

#endif
