#include "HashTable.h"
#include "TextNormalize.h"
#include <iostream>
#include <iomanip>

using namespace std;

HashTable::HashTable()
{
    tableSize = HASH_TABLE_SIZE;
    entryCount = 0;
    buckets = new KeywordEntry*[tableSize];
    for (int i = 0; i < tableSize; i++)
    {
        buckets[i] = nullptr;
    }
}

HashTable::~HashTable()
{
    for (int i = 0; i < tableSize; i++)
    {
        KeywordEntry* entry = buckets[i];
        while (entry != nullptr)
        {
            KeywordEntry* next = entry->next;
            delete entry;               // also frees the entry's IdList
            entry = next;
        }
    }
    delete[] buckets;
}

// Polynomial string hash: h = h * 31 + character, then modulo the (prime) table size.
// The multiplier makes "abc" and "cab" hash differently; unsigned arithmetic
// wraps around instead of overflowing; the prime size spreads keys evenly.
unsigned int HashTable::hashValue(const string& key) const
{
    unsigned int h = 0;
    for (size_t i = 0; i < key.size(); i++)
    {
        h = h * 31u + static_cast<unsigned char>(key[i]);
    }
    return h;
}

int HashTable::bucketOf(const string& keyword) const
{
    return static_cast<int>(hashValue(normalizeKey(keyword)) % static_cast<unsigned int>(tableSize));
}

// Walks one chain and compares the FULL key: the same bucket does not mean the same word.
HashTable::KeywordEntry* HashTable::findEntry(const string& key, int bucket) const
{
    for (KeywordEntry* entry = buckets[bucket]; entry != nullptr; entry = entry->next)
    {
        if (entry->keyword == key)
        {
            return entry;
        }
    }
    return nullptr;
}

bool HashTable::insertKeyword(const string& keyword, int documentId)
{
    string key = normalizeKey(keyword);
    if (key.empty())
    {
        return false;
    }

    int bucket = bucketOf(key);
    KeywordEntry* entry = findEntry(key, bucket);
    if (entry == nullptr)
    {
        entry = new KeywordEntry(key);
        entry->next = buckets[bucket];      // new entry goes to the front of the chain
        buckets[bucket] = entry;
        entryCount++;
    }
    return entry->ids.insert(documentId);
}

const IdList* HashTable::searchKeyword(const string& keyword) const
{
    string key = normalizeKey(keyword);
    if (key.empty())
    {
        return nullptr;
    }
    KeywordEntry* entry = findEntry(key, bucketOf(key));
    if (entry == nullptr)
    {
        return nullptr;
    }
    return &entry->ids;
}

bool HashTable::removeDocumentFromKeyword(const string& keyword, int documentId)
{
    string key = normalizeKey(keyword);
    if (key.empty())
    {
        return false;
    }

    int bucket = bucketOf(key);
    KeywordEntry* previous = nullptr;
    KeywordEntry* entry = buckets[bucket];
    while (entry != nullptr && entry->keyword != key)
    {
        previous = entry;
        entry = entry->next;
    }
    if (entry == nullptr)
    {
        return false;
    }

    if (!entry->ids.remove(documentId))
    {
        return false;
    }

    if (entry->ids.size() == 0)             // no document uses this keyword any more
    {
        if (previous == nullptr)
        {
            buckets[bucket] = entry->next;
        }
        else
        {
            previous->next = entry->next;
        }
        delete entry;
        entryCount--;
    }
    return true;
}

int HashTable::getEntryCount() const
{
    return entryCount;
}

int HashTable::getBucketsUsed() const
{
    int used = 0;
    for (int i = 0; i < tableSize; i++)
    {
        if (buckets[i] != nullptr)
        {
            used++;
        }
    }
    return used;
}

int HashTable::getLongestChain() const
{
    int longest = 0;
    for (int i = 0; i < tableSize; i++)
    {
        int length = 0;
        for (const KeywordEntry* entry = buckets[i]; entry != nullptr; entry = entry->next)
        {
            length++;
        }
        if (length > longest)
        {
            longest = length;
        }
    }
    return longest;
}

double HashTable::getLoadFactor() const
{
    return static_cast<double>(entryCount) / tableSize;
}

void HashTable::printStats() const
{
    int used = getBucketsUsed();
    cout << "  Table size (buckets): " << tableSize << endl;
    cout << "  Entries (distinct keys): " << entryCount << endl;
    cout << "  Buckets used: " << used << " of " << tableSize << endl;
    cout << "  Empty buckets: " << (tableSize - used) << endl;
    cout << "  Longest chain: " << getLongestChain() << endl;
    cout << "  Keys that share a bucket (collisions): " << (entryCount - used) << endl;
    cout << "  Load factor: " << fixed << setprecision(2) << getLoadFactor() << endl;
    cout.unsetf(ios::floatfield);
}

void HashTable::displayTable() const
{
    for (int i = 0; i < tableSize; i++)
    {
        if (buckets[i] == nullptr)
        {
            continue;
        }
        cout << "  [" << i << "] ";
        for (const KeywordEntry* entry = buckets[i]; entry != nullptr; entry = entry->next)
        {
            cout << entry->keyword << " -> {";
            for (int k = 0; k < entry->ids.size(); k++)
            {
                if (k > 0)
                {
                    cout << ", ";
                }
                cout << entry->ids.getAt(k);
            }
            cout << "}";
            if (entry->next != nullptr)
            {
                cout << "  |  ";
            }
        }
        cout << endl;
    }
}
