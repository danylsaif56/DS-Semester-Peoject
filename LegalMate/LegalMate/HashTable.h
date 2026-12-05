#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include "IdList.h"
#include "Constants.h"

// Hash table with separate chaining: key (string) -> list of document IDs.
// Used twice by SystemManager: once keyed by tag (keyword index) and once
// keyed by category name (category index).
class HashTable
{
private:
    struct KeywordEntry
    {
        std::string keyword;
        IdList ids;                 // every document that has this keyword
        KeywordEntry* next;         // next entry in the same bucket (chaining)

        KeywordEntry(const std::string& key) : keyword(key), next(nullptr) {}
    };

    KeywordEntry** buckets;         // array of chain heads
    int tableSize;
    int entryCount;                 // number of distinct keys stored

    unsigned int hashValue(const std::string& key) const;
    KeywordEntry* findEntry(const std::string& key, int bucket) const;

public:
    HashTable();
    ~HashTable();

    // The table owns its entries, so copying is not allowed.
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Normalizes the keyword and adds the ID under it (creating the entry if needed).
    // Returns true if the ID was added; false if the keyword is empty or the ID was already there.
    bool insertKeyword(const std::string& keyword, int documentId);

    // IDs stored under the keyword, or nullptr if the keyword is not present.
    // The pointer is only valid until the table is changed.
    const IdList* searchKeyword(const std::string& keyword) const;

    // Removes the ID from the keyword; deletes the entry when its list becomes empty.
    bool removeDocumentFromKeyword(const std::string& keyword, int documentId);

    // Bucket number of a keyword (after normalizing). Useful for explaining/testing collisions.
    int bucketOf(const std::string& keyword) const;

    int getEntryCount() const;      // distinct keys
    int getBucketsUsed() const;     // buckets with at least one entry
    int getLongestChain() const;
    double getLoadFactor() const;   // entries / table size

    void printStats() const;
    void displayTable() const;
};

#endif
